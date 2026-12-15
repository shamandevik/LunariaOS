"""Install just the Lunaria payload and desktop entries. Do not edit user files."""
from pathlib import Path
from tempfile import NamedTemporaryFile
import argparse
import hashlib
import json
import os

here = Path(__file__).resolve().parent
src = here.parent
p = argparse.ArgumentParser()
p.add_argument('action', choices=['install', 'uninstall'])
p.add_argument('--stage', type=Path, help='Собрать копию дерева установки в пустом каталоге')
args = p.parse_args()
root = args.stage.resolve() if args.stage else Path('/')
if args.stage:
    if root == Path('/') or os.geteuid() == 0:
        p.error('Для проверки выберите отдельный каталог без sudo.')
elif os.geteuid() != 0:
    p.error('Для записи в /usr нужен sudo. Для проверки используйте --stage КАТАЛОГ.')
lib = Path('usr/local/lib/lunaria-session')
apps = Path('usr/share/applications')
entry = Path('usr/share/wayland-sessions/lunaria.desktop')
record = root / lib / '.lunaria-manifest.json'


def fail(message):
    raise SystemExit(message)


def validate(path):
    if path.is_absolute() or '..' in path.parts or path == Path('.'):
        fail('Недопустимый путь ' + str(path))
    if not (lib in path.parents or path == entry or
            (path.parent == apps and path.match('local.lunaria.*.desktop'))):
        fail('Путь вне пакета ' + str(path))
    if (root / path).resolve() != root / path:
        fail('Символьная ссылка в пути назначения ' + str(root / path))
    return root / path


def digest(b):
    return hashlib.sha256(b).hexdigest()


def write(path, data, mode):
    path.parent.mkdir(mode=0o755, parents=True, exist_ok=True)
    with NamedTemporaryFile(dir=path.parent, delete=False) as tmp:
        tmp.write(data)
        os.fchmod(tmp.fileno(), mode)
    Path(tmp.name).replace(path)


os.umask(0o022)
validate(record.relative_to(root))
old = {}
if record.is_file():
    old = {Path(k): v for k, v in json.loads(record.read_text()).items()}
elif (root / lib).exists():
    fail(f'Чужой каталог {root / lib}. Установка отменена.')
for key, expected in old.items():
    path = validate(key)
    if path.exists() and digest(path.read_bytes()) != expected:
        fail('Файл изменён после установки, сохраняю его. Проверьте ' + str(path))

if args.action == 'uninstall':
    if not record.is_file():
        fail('Запись об установке Lunaria не найдена.')
    for key in sorted(old, key=lambda x: x != entry):
        (root / key).unlink(missing_ok=True)
    record.unlink()
    for path in [root / lib / 'files', root / lib]:
        if path.is_dir() and not any(path.iterdir()):
            path.rmdir()
    print('Сеанс Lunaria удалён. Личные данные оставлены на месте.')
else:
    for binary in ['kwin_wayland', 'dbus-run-session', 'dbus-update-activation-environment', 'Xwayland']:
        if not os.access(Path('/usr/bin') / binary, os.X_OK):
            fail(f'Не найден /usr/bin/{binary}')
    payload = {}
    def add(source, destination, mode=0o644):
        if not source.is_file() or source.is_symlink():
            fail(f'Сначала соберите проект. Отсутствует обычный файл {source}')
        if mode == 0o755 and not os.access(source, os.X_OK):
            fail(f'Файл не является исполняемым {source}')
        path = validate(destination)
        if path.exists() and destination not in old:
            fail(f'Остановлено, чтобы сохранить чужой файл {path}')
        payload[destination] = (source.read_bytes(), mode)

    for name in ['start-session', 'start-shell']:
        add(here / name, lib / name, 0o755)
    for name in ['lunaria', 'lunaria-files', 'lunaria-shell','lunaria-terminal']:
        add(src / name, lib / name, 0o755)
    for component in ['Desktop', 'Panel', 'Flyouts', 'Toast', 'TaskStrip', 'App', 'Preview',
                      'SettingsPane', 'SettingsDetails', 'Pins', 'Notes', 'Music', 'Calc', 'Photos', 'Clock']:
        if not (src / (component + '.qml')).is_file():
            fail(f'Отсутствует компонент {component}.qml. Установка отменена.')
    for item in sorted([*src.glob('*.qml'), *src.glob('*.svg')]):
        add(item, lib / item.name)
    for name in ['LunariaDay.png', 'LunariaNight.png', 'LunariaDay.colors',
                 'LunariaNight.colors', 'files/folder.svg', 'files/photos.svg']:
        add(src / name, lib / name)
    for item in sorted((here / 'applications').glob('local.lunaria.*.desktop')):
        add(item, apps / item.name)
    add(here / 'lunaria.desktop', entry)
    for key, (data, mode) in payload.items():
        if key.parent == apps:
            for line in data.decode().splitlines():
                if line.startswith(('Icon=/', 'TryExec=/')):
                    local = Path(line.split('=/', 1)[1])
                    if local not in payload:
                        fail(f'Не хватает ресурса {local} для {key.name}.')
    for key, (data, mode) in payload.items():
        write(root / key, data, mode)
    for key in old.keys() - payload.keys():
        (root / key).unlink(missing_ok=True)
    manifest = {str(k): digest(v[0]) for k, v in payload.items()}
    write(record, json.dumps(manifest, indent=2).encode(), 0o644)
    print(f'Готово. Запись сеанса — {root / entry}')
