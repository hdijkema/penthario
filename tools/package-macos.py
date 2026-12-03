#!/usr/bin/env python3
"""Deploy the native app and PostgreSQL client tools, check a mounted DMG, then publish it locally."""
import argparse
import os
from pathlib import Path
import plistlib
import re
import shutil
import subprocess
import sys
import tempfile


def run(arguments, **options):
    """Run a packaging command and fail immediately on an unsuccessful exit."""
    return subprocess.run([str(arg) for arg in arguments], check=True, **options)


def sign_code(path: Path, identity: str, deep: bool = False,
              hardened_runtime: bool = True) -> None:
    """Sign code ad hoc for local builds or with hardened runtime for distribution."""
    arguments = ['codesign', '--force']
    if identity and hardened_runtime:
        arguments.extend(['--options', 'runtime', '--timestamp'])
    elif identity:
        arguments.append('--timestamp')
    if deep:
        arguments.append('--deep')
    arguments.extend(['--sign', identity or '-', path])
    run(arguments)


def notarize_image(image: Path, profile: str, keychain: Path | None = None) -> None:
    """Submit a signed distribution image, wait for Apple's result and staple its ticket."""
    arguments = ['xcrun', 'notarytool', 'submit', image, '--keychain-profile', profile]
    if keychain is not None:
        arguments.extend(['--keychain', keychain])
    arguments.append('--wait')
    run(arguments)
    run(['xcrun', 'stapler', 'staple', image])
    run(['xcrun', 'stapler', 'validate', image])


def check_dependencies(file: Path, load_commands: str) -> None:
    """Reject non-system absolute library imports in otool -l output.

    LC_ID_DYLIB names the inspected library itself, so only load/re-export
    commands participate in the dependency check; paths are never rewritten here.
    """
    dependencies = re.findall(
        r'cmd LC_(?:LOAD_DYLIB|LOAD_WEAK_DYLIB|REEXPORT_DYLIB|LAZY_LOAD_DYLIB|LOAD_UPWARD_DYLIB)'
        r'\s+cmdsize \d+\s+name (.*?) \(offset', load_commands)
    for dependency in dependencies:
        if dependency.startswith('/') and not dependency.startswith(('/usr/lib/', '/System/Library/')):
            raise ValueError(f'External dependency left in {file}: {dependency}')


def move_license_notices(app: Path) -> None:
    """Keep plain-text notices in Resources, outside the bundle's code directory."""
    binaries = app / 'Contents/MacOS'
    resources = app / 'Contents/Resources'
    for notice in binaries.iterdir():
        if notice.is_file() and notice.suffix.lower() == '.txt' and any(
                kind in notice.name.lower() for kind in ('license', 'copying')):
            resources.mkdir(exist_ok=True)
            shutil.move(notice, resources / notice.name)


def copy_homebrew_notices(licenses: Path) -> None:
    """Copy installed libpq/dependency notices; Homebrew failures stop packaging."""
    formulae = ['libpq'] + subprocess.check_output(['brew', 'deps', '--formula', 'libpq'], text=True).splitlines()
    for formula in formulae:
        prefix = Path(subprocess.check_output(['brew', '--prefix', formula], text=True).strip())
        for source in prefix.iterdir():
            if source.is_file() and re.match(r'(?i)(license|copying|copyright|notice)', source.name):
                destination = licenses / formula
                destination.mkdir(exist_ok=True)
                shutil.copy2(source, destination / source.name)


def package(build: Path, pg: Path, requested_version: str, identity: str, notary_profile: str,
            notary_keychain: Path | None = None) -> None:
    """Bundle the native app and client tools, sign and verify an arm64 DMG."""
    if sys.platform != 'darwin' or os.uname().machine != 'arm64':
        raise ValueError('This initial DMG package requires native Apple Silicon macOS.')
    if bool(identity) != bool(notary_profile):
        raise ValueError('Developer ID signing and a notarization profile must be configured together.')
    if notary_keychain is not None and not notary_profile:
        raise ValueError('A notarization keychain requires a signing identity and profile.')
    project = Path(__file__).resolve().parents[1]
    work = Path(tempfile.mkdtemp(prefix='packaging-', dir=build))
    reports = work / 'reports'
    reports.mkdir()
    image_root = work / 'image'
    image_root.mkdir()
    app = image_root / 'penthario.app'
    shutil.copytree(build / 'penthario.app', app, symlinks=True)
    move_license_notices(app)
    with (app / 'Contents/Info.plist').open('rb') as stream:
        info = plistlib.load(stream)
    version = info['CFBundleShortVersionString']
    if not re.fullmatch(r'(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)', version):
        raise ValueError('The bundle does not contain a numeric application version.')
    if requested_version and requested_version != version:
        raise ValueError('Bundle version differs from the requested release version.')
    icon = app / 'Contents/Resources' / info['CFBundleIconFile']
    if not icon.is_file():
        raise ValueError('The macOS application icon is missing.')
    binaries = app / 'Contents/MacOS'
    frameworks = app / 'Contents/Frameworks'
    frameworks.mkdir(exist_ok=True)
    tools = ['pg_dump', 'pg_restore', 'psql', 'createdb', 'dropdb']
    dependency_arguments = ['dylibbundler', '-b', '-cd', '-of', '-d', frameworks,
                            '-p', '@executable_path/../Frameworks/', '-x', binaries / 'penthario']
    for tool in tools:
        shutil.copy2(pg / 'bin' / tool, binaries / tool, follow_symlinks=True)
        (binaries / tool).chmod((binaries / tool).stat().st_mode | 0o200)
        dependency_arguments.extend(['-x', binaries / tool])
    run(dependency_arguments)
    executable = binaries / 'penthario'
    licenses = app / 'Contents/Resources/licenses'
    licenses.mkdir(parents=True, exist_ok=True)
    shutil.copytree(build / 'notices', licenses, dirs_exist_ok=True)
    for name in ['LICENSE', 'README.md']:
        shutil.copy2(project / name, licenses / name)
    copy_homebrew_notices(licenses)
    # Fail on development-machine paths left by deployment; system libraries stay external.
    linked_binaries = []
    audit = []
    for file in app.rglob('*'):
        if not file.is_file() or file.is_symlink():
            continue
        kind = subprocess.check_output(['file', '-b', str(file)], text=True)
        if 'Mach-O' not in kind:
            continue
        linked_binaries.append(file)
        file.chmod(file.stat().st_mode | 0o200)
        run(['lipo', file, '-verify_arch', 'arm64'])
        load_commands = subprocess.check_output(['otool', '-l', str(file)], text=True)
        rpaths = re.findall(r'cmd LC_RPATH\s+cmdsize \d+\s+path (.*?) \(offset', load_commands)
        for path in dict.fromkeys(rpaths):
            if path.startswith('/') and not path.startswith(('/usr/lib/', '/System/Library/')):
                run(['install_name_tool', '-delete_rpath', path, file])
        if file.parent == binaries and '@executable_path/../Frameworks' not in rpaths:
            run(['install_name_tool', '-add_rpath', '@executable_path/../Frameworks', file])
        output = subprocess.check_output(['otool', '-L', str(file)], text=True)
        audit.append(output)
        # Retain the inspected libraries even when a later dependency fails validation.
        (reports / 'dependencies.txt').write_text('\n'.join(audit))
        check_dependencies(file, load_commands)
    for file in linked_binaries:
        sign_code(file, identity)
    sign_code(app, identity, deep=not identity)
    run(['codesign', '--verify', '--deep', '--strict', app])
    (reports / 'signing-mode.txt').write_text(
        'developer-id\n' if identity else 'ad-hoc (not notarized)\n', encoding='utf-8')
    if not identity:
        shutil.copy2(project / 'assets/macos/README-ad-hoc.txt', image_root / 'Read me - macOS.txt')
    (image_root / 'Applications').symlink_to('/Applications', target_is_directory=True)
    suffix = '-' + version if requested_version else ''
    image = work / f'penthario{suffix}-macos-arm64.dmg'
    run(['hdiutil', 'create', '-volname', 'Penthario', '-srcfolder', image_root,
         '-format', 'UDZO', image])
    run(['hdiutil', 'verify', image])
    if identity:
        sign_code(image, identity, hardened_runtime=False)
        notarize_image(image, notary_profile, notary_keychain)
    mount = work / 'mounted'
    mount.mkdir()
    run(['hdiutil', 'attach', '-readonly', '-nobrowse', '-mountpoint', mount, image])
    try:
        mounted = mount / app.name
        run(['codesign', '--verify', '--deep', '--strict', mounted])
        environment = dict(os.environ, PATH='/usr/bin:/bin:/usr/sbin:/sbin')
        for key in ['DYLD_LIBRARY_PATH', 'DYLD_FRAMEWORK_PATH']:
            environment.pop(key, None)
        for language in ['nl', 'en', 'de']:
            report = reports / f'startup-{language}.txt'
            run([mounted / 'Contents/MacOS/penthario', '--language', language, '--startup-check',
                 '--settings-file', work / f'settings-{language}.json', '--startup-report', report],
                env=environment, timeout=30)
            if f'Application version: {version}' not in report.read_text():
                raise ValueError('Mounted application startup/version check failed.')
        with (reports / 'postgresql-tools.txt').open('w') as log:
            for tool in tools:
                run([mounted / 'Contents/MacOS' / tool, '--version'], env=environment, stdout=log, timeout=15)
    finally:
        run(['hdiutil', 'detach', mount])
    output = project / 'dist'
    output.mkdir(exist_ok=True)
    shutil.copy2(image, output / image.name)
    print(f'Created and checked {output / image.name}')


def main(argv: list[str] | None = None) -> None:
    """Keep the custom keychain with its profile from CLI/environment to submission."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build-dir', type=Path, required=True)
    parser.add_argument('--pg-root', type=Path, required=True)
    parser.add_argument('--version', default='')
    parser.add_argument('--signing-identity', default=os.environ.get('PENTHARIO_SIGNING_IDENTITY', ''))
    parser.add_argument('--notary-profile', default=os.environ.get('PENTHARIO_NOTARY_PROFILE', ''))
    parser.add_argument('--notary-keychain', default=os.environ.get('PENTHARIO_NOTARY_KEYCHAIN', ''))
    args = parser.parse_args(argv)
    package(args.build_dir.resolve(), args.pg_root.resolve(), args.version,
            args.signing_identity, args.notary_profile,
            Path(args.notary_keychain) if args.notary_keychain else None)


if __name__ == '__main__':
    main()
