# SPDX-License-Identifier: AGPL-3.0-only
"""Linux MultiCloud provider dialog. Run only from trusted local installation."""
import fcntl
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import gi
gi.require_version('Gtk','3.0')
from gi.repository import Gtk, GLib
sys.path.insert(0, str(Path(__file__).resolve().parent))
from probe import snap
from snap_pages import pages

BASE = Path(__file__).resolve().parent
HOME = Path.home()
DATA = HOME/'.config/OrcaSlicer-MultiCloud'


def alert(message):
    d = Gtk.MessageDialog(text='OrcaSlicer MultiCloud', buttons=Gtk.ButtonsType.CLOSE)
    d.format_secondary_text(message)
    d.run()
    d.destroy()


def show_snap(number, routes):
    urls = pages(number, routes)
    gi.require_version('WebKit2','4.1')
    from gi.repository import WebKit2
    win = Gtk.Window(title='OrcaSlicer MultiCloud · 快造云')
    win.set_default_size(1100,720)
    win.connect('destroy', lambda *_: Gtk.main_quit())
    box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)
    bar = Gtk.Box(spacing=8)
    web = WebKit2.WebView.new_with_context(WebKit2.WebContext.new_ephemeral())
    web.get_settings().set_enable_write_console_messages_to_stdout(False)
    for label, key in [('快造首页与账号','home_page'),('设备管理','device_control')]:
        b = Gtk.Button(label=label)
        b.connect('clicked',lambda _,k=key: web.load_uri(urls[k]))
        bar.pack_start(b,False,False,0)
    box.pack_start(bar,False,False,0)
    box.pack_start(web,True,True,0)
    win.add(box)
    win.show_all()
    passed = []
    if os.getenv('MC_OFFLINE_TEST'):
        def loaded(view, event):
            if event == WebKit2.LoadEvent.FINISHED and view.get_uri()==urls['home_page']:
                passed.append(True)
                GLib.timeout_add(1400,lambda: win.destroy())
        web.connect('load-changed',loaded)
        GLib.timeout_add_seconds(15, lambda: win.destroy())
    web.load_uri(urls['home_page'])
    Gtk.main()
    if os.getenv('MC_OFFLINE_TEST') and not passed:
        raise RuntimeError('Home view not loaded')
    return {'opened':True}


def publish_routes(number, routes):
    # No UI or account data in this channel. EOF means the native pane is gone.
    urls = pages(number, routes)
    for key in ('device_control','home_page'):
        value = urls[key]
        if any(ord(c)<32 for c in value) or len(value)>2048:
            raise ValueError('Invalid page')
        print(value, flush=True)
    sys.stdin.buffer.read(1)
    return {'opened': True}


def open_snap(display=show_snap):
    image = HOME/'AppImages/snapmaker_orca.appimage'
    with tempfile.TemporaryDirectory(prefix='mc-snap-') as tmp:
        folder = Path(tmp)/'vendor'
        offset = subprocess.check_output([image,'--appimage-offset'],timeout=6).strip()
        if not offset.isdigit():
            raise ValueError('Unknown AppImage format')
        subprocess.run(['unsquashfs','-q','-no-progress','-offset',offset.decode(),'-d',folder,
                        image,'resources/snapmaker_control_linux_x64','resources/web/flutter_web'],
                       check=True,timeout=45,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
        private = DATA/'snapmaker'
        private.mkdir(mode=0o700,parents=True,exist_ok=True)
        prior = os.environ.copy()
        try:
            os.environ.update(HOME=str(private),XDG_CONFIG_HOME=str(private/'config'),
                              XDG_CACHE_HOME=str(private/'cache'),XDG_DATA_HOME=str(private/'data'))
            def ready(number,routes):
                os.environ.update(prior)
                return display(number,routes)
            result = snap(str(folder/'resources'),ready)
        finally:
            os.environ.clear()
            os.environ.update(prior)
        if not result.get('opened'):
            raise RuntimeError('Gateway unavailable')


def main(brand):
    if brand not in ('flashforge','snapmaker'):
        return 2
    cfg = json.loads((DATA/'OrcaSlicer.conf').read_text(encoding='utf8'))
    app = cfg['app']
    if app.get('stealth_mode') is not False or cfg.get('firstguide',{}).get('finish') is not True:
        alert('请先完成引导，并在偏好设置 → 在线中手动关闭隐身模式。')
        return 1
    if brand not in app.get('cloud_providers','').split(';'):
        if len(sys.argv) != 3 or sys.argv[2] != '--preview':
            alert('请先在在线设置中启用该品牌。')
            return 1
        name = '快造' if brand == 'snapmaker' else '闪铸'
        dlg = Gtk.MessageDialog(text='临时测试 · '+name+'云', buttons=Gtk.ButtonsType.OK_CANCEL)
        dlg.format_secondary_text('仅本次打开云服务窗口，不更改厂商开关。继续吗？')
        accepted = dlg.run() == Gtk.ResponseType.OK
        dlg.destroy()
        if not accepted:
            return 1
    with (DATA/(brand+'.lock')).open('a') as lock:
        fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
        if brand == 'snapmaker':
            open_snap()
        else:
            ff = HOME/'AppImages/flash-studio-1.7.9'
            subprocess.run([BASE/'flash-cloud',ff/'bin/libFlashNetwork.so',
                            ff/'resources/data/FLASHNETWORK9.DAT'],check=True)
    return 0


if __name__ == '__main__':
    os.umask(0o077)
    try:
        if sys.argv[1:] == ['--embedded']:
            cfg = json.loads((DATA/'OrcaSlicer.conf').read_text(encoding='utf8'))
            app = cfg['app']
            if (app.get('stealth_mode') is not False or cfg.get('firstguide',{}).get('finish') is not True
                    or 'snapmaker' not in app.get('cloud_providers','').split(';')):
                sys.exit(2)
            with (DATA/'snapmaker.lock').open('a') as lock:
                fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
                open_snap(publish_routes)
            sys.exit(0)
        sys.exit(main(sys.argv[1]))
    except BlockingIOError:
        if '--embedded' in sys.argv: sys.exit(3)
        alert('该服务窗口已打开。')
    except Exception:
        if '--embedded' in sys.argv: sys.exit(4)
        alert('无法打开云服务。请核对本机组件、安装版本与配置。')
        sys.exit(1)
