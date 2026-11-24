// Helper of `headless-run --window-shot`: a solid backdrop window and a monitor capture.
//
//   gjs -m window-shot.js backdrop <colour-file> <ready-file>
//   gjs -m window-shot.js capture <out.png>
//
// Both talk to the private session of headless-run (mutter owns org.gnome.Mutter.ScreenCast there).
//
// backdrop: a fullscreen, undecorated window in the colour named by the first word of <colour-file>
//   (black | white), polled every 100 ms. It is mapped BEFORE the app, so the app's window stacks on
//   top and everything around its shadow shows the backdrop. <ready-file> is created once mapped.
// capture: one frame of the monitor at its PHYSICAL resolution, via mutter's ScreenCast API and
//   gst-launch (pipewiresrc). The last of 15 frames is kept: the first can predate the last paint.
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';

const [mode, a, b] = ARGV;

function backdrop(colourFile, readyFile) {
    // Imported only here: capture must not need a display connection of its own.
    const Gtk = imports.gi.versions.Gtk ? imports.gi.Gtk : (imports.gi.versions.Gtk = '4.0', imports.gi.Gtk);
    Gtk.init();
    const css = new Gtk.CssProvider();
    const paint = name => {
        css.load_from_string(`window.backdrop-shot { background: ${name === 'white' ? '#ffffff' : '#000000'}; }`);
    };
    paint('black');
    Gtk.StyleContext.add_provider_for_display(
        imports.gi.Gdk.Display.get_default(),
        css,
        Gtk.STYLE_PROVIDER_PRIORITY_USER,
    );
    const win = new Gtk.Window({ decorated: false, title: 'headless-run backdrop' });
    win.add_css_class('backdrop-shot');
    win.fullscreen();
    win.connect('map', () => GLib.file_set_contents(readyFile, 'ready'));
    win.present();
    let last = 'black';
    GLib.timeout_add(GLib.PRIORITY_DEFAULT, 100, () => {
        try {
            const [, bytes] = GLib.file_get_contents(colourFile);
            const want = new TextDecoder().decode(bytes).trim();
            if ((want === 'black' || want === 'white') && want !== last) {
                last = want;
                paint(want);
            }
        } catch (_e) {
            // the file is rewritten by the caller; a half-written read just retries
        }
        return GLib.SOURCE_CONTINUE;
    });
    GLib.MainLoop.new(null, false).run();
}

function capture(out) {
    const bus = Gio.bus_get_sync(Gio.BusType.SESSION, null);
    const call = (path, iface, method, params, type) =>
        bus.call_sync('org.gnome.Mutter.ScreenCast', path, iface, method, params,
            GLib.VariantType.new(type), Gio.DBusCallFlags.NONE, 10000, null);
    const session = call('/org/gnome/Mutter/ScreenCast', 'org.gnome.Mutter.ScreenCast', 'CreateSession',
        new GLib.Variant('(a{sv})', [{}]), '(o)').deepUnpack()[0];
    const stream = call(session, 'org.gnome.Mutter.ScreenCast.Session', 'RecordMonitor',
        new GLib.Variant('(sa{sv})', ['Meta-0', {}]), '(o)').deepUnpack()[0];
    const loop = GLib.MainLoop.new(null, false);
    let node = null;
    bus.signal_subscribe('org.gnome.Mutter.ScreenCast', 'org.gnome.Mutter.ScreenCast.Stream',
        'PipeWireStreamAdded', stream, null, Gio.DBusSignalFlags.NONE, (_c, _s, _p, _i, _n, params) => {
            node = params.deepUnpack()[0];
            loop.quit();
        });
    call(session, 'org.gnome.Mutter.ScreenCast.Session', 'Start', null, '()');
    GLib.timeout_add_seconds(GLib.PRIORITY_DEFAULT, 10, () => (loop.quit(), GLib.SOURCE_REMOVE));
    loop.run();
    if (node === null) {
        printerr('window-shot: no PipeWire stream appeared');
        imports.system.exit(1);
    }
    const gst = Gio.Subprocess.new(['timeout', '15', 'gst-launch-1.0', '-q', 'pipewiresrc', `path=${node}`,
        'num-buffers=15', '!', 'videoconvert', '!', 'pngenc', 'snapshot=false', '!', 'multifilesink',
        `location=${out}.%d.png`], Gio.SubprocessFlags.NONE);
    gst.wait(null);
    call(session, 'org.gnome.Mutter.ScreenCast.Session', 'Stop', null, '()');
    let last = -1;
    for (let i = 0; i < 15 && GLib.file_test(`${out}.${i}.png`, GLib.FileTest.EXISTS); i++) last = i;
    if (last < 0) {
        printerr('window-shot: gstreamer wrote no frame');
        imports.system.exit(1);
    }
    Gio.File.new_for_path(`${out}.${last}.png`).move(Gio.File.new_for_path(out), Gio.FileCopyFlags.OVERWRITE, null, null);
    for (let i = 0; i < 15; i++) GLib.unlink(`${out}.${i}.png`);
}

if (mode === 'backdrop' && a && b) backdrop(a, b);
else if (mode === 'capture' && a) capture(a);
else {
    printerr('usage: window-shot.js backdrop <colour-file> <ready-file> | capture <out.png>');
    imports.system.exit(2);
}
