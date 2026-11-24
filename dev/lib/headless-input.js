// Pointer and keyboard input for the app under `headless-run`, through mutter's RemoteDesktop API on
// the private session bus — nothing reaches the person's own desktop.
//
//   gjs -m dev/lib/headless-input.js <step> [<step> …]
//
// Steps, run in order, each followed by 400 ms for the app to react:
//   click X Y     left click at monitor pixel X,Y (the monitor is the --size of headless-run)
//   key KEYSYM    press and release one X keysym, e.g. 0xff09 Tab, 0xff0d Return, 0xff08 BackSpace
//   type TEXT     type TEXT character by character (Latin-1 keysyms; \n becomes Return)
//   wait MS       let the app run for MS milliseconds
//
// Find coordinates with a monitor capture first: `gjs -m dev/lib/window-shot.js capture OUT.png`.
// Measured with mutter 50 --headless: an absolute pointer motion moves the cursor but does not make the
// window under it see the pointer (no enter, clicks lost); one relative motion afterwards does. Touch
// events are dropped, the virtual seat has no touch device.
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';

const RD = 'org.gnome.Mutter.RemoteDesktop';
const SC = 'org.gnome.Mutter.ScreenCast';
const BTN_LEFT = 0x110;
const SHIFT_L = 0xffe1;

const bus = Gio.bus_get_sync(Gio.BusType.SESSION, null);
const call = (dest, path, iface, method, params, type = null) =>
    bus.call_sync(dest, path, iface, method, params, type && GLib.VariantType.new(type),
        Gio.DBusCallFlags.NONE, 10000, null);
const context = GLib.MainContext.default();
const run = ms => {
    const end = Date.now() + ms;
    while (Date.now() < end) {
        context.iteration(false);
        GLib.usleep(10000);
    }
};

const steps = ARGV.slice();
if (steps.length === 0) {
    printerr('usage: headless-input.js click X Y | key KEYSYM | type TEXT | wait MS …');
    imports.system.exit(2);
}

// Absolute motion needs a stream to map coordinates, so a screencast session rides along.
const session = call(RD, '/org/gnome/Mutter/RemoteDesktop', RD, 'CreateSession', null, '(o)').deepUnpack()[0];
const sessionId = call(RD, session, 'org.freedesktop.DBus.Properties', 'Get',
    new GLib.Variant('(ss)', [`${RD}.Session`, 'SessionId']), '(v)').deepUnpack()[0].deepUnpack();
const cast = call(SC, '/org/gnome/Mutter/ScreenCast', SC, 'CreateSession',
    new GLib.Variant('(a{sv})', [{ 'remote-desktop-session-id': new GLib.Variant('s', sessionId) }]), '(o)')
    .deepUnpack()[0];
const stream = call(SC, cast, `${SC}.Session`, 'RecordMonitor', new GLib.Variant('(sa{sv})', ['Meta-0', {}]), '(o)')
    .deepUnpack()[0];
let streamReady = false;
bus.signal_subscribe(SC, `${SC}.Stream`, 'PipeWireStreamAdded', stream, null, Gio.DBusSignalFlags.NONE,
    () => { streamReady = true; });
call(RD, session, `${RD}.Session`, 'Start', null);
for (let i = 0; i < 100 && !streamReady; i++) run(50);

const notify = (method, signature, values) =>
    call(RD, session, `${RD}.Session`, method, new GLib.Variant(signature, values));
const keysym = sym => {
    notify('NotifyKeyboardKeysym', '(ub)', [sym, true]);
    run(20);
    notify('NotifyKeyboardKeysym', '(ub)', [sym, false]);
    run(20);
};

while (steps.length > 0) {
    const step = steps.shift();
    if (step === 'click') {
        const x = Number(steps.shift()), y = Number(steps.shift());
        notify('NotifyPointerMotionAbsolute', '(sdd)', [stream, x - 1, y]);
        run(50);
        notify('NotifyPointerMotionRelative', '(dd)', [1, 0]);
        run(150);
        notify('NotifyPointerButton', '(ib)', [BTN_LEFT, true]);
        run(60);
        notify('NotifyPointerButton', '(ib)', [BTN_LEFT, false]);
    } else if (step === 'key') {
        keysym(Number(steps.shift()));
    } else if (step === 'type') {
        for (const ch of steps.shift()) {
            if (ch === '\n') keysym(0xff0d);
            else if (ch !== ch.toLowerCase()) {
                // mutter types '#' and '$' from their keysyms but drops 'A'–'Z'; Shift + the letter works
                notify('NotifyKeyboardKeysym', '(ub)', [SHIFT_L, true]);
                keysym(ch.toLowerCase().codePointAt(0));
                notify('NotifyKeyboardKeysym', '(ub)', [SHIFT_L, false]);
            } else keysym(ch.codePointAt(0));
        }
    } else if (step === 'wait') {
        run(Number(steps.shift()));
        continue;
    } else {
        printerr(`headless-input: unknown step "${step}"`);
        imports.system.exit(2);
    }
    run(400);
}
call(RD, session, `${RD}.Session`, 'Stop', null);
