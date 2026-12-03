#!/usr/bin/env python3
"""Check Mach-O dependency auditing without requiring macOS commands or signing."""
from pathlib import Path
import os
import runpy
import shutil
import subprocess
import tempfile
import unittest
from unittest.mock import Mock, call, patch

ROOT = Path(__file__).resolve().parents[1]
packaging = runpy.run_path(str(ROOT / 'tools/package-macos.py'))
check_dependencies = packaging['check_dependencies']
move_license_notices = packaging['move_license_notices']
sign_code = packaging['sign_code']
notarize_image = packaging['notarize_image']
main = packaging['main']
copy_homebrew_notices = packaging['copy_homebrew_notices']


def bash_executable():
    """Use a POSIX shell, including Git Bash for portable Windows fixtures."""
    bash = shutil.which('bash')
    if not bash:
        git = shutil.which('git')
        candidate = Path(git).parent.parent / 'bin/bash.exe' if git else None
        if candidate and candidate.is_file():
            bash = str(candidate)
    return bash


class MacPackagingTest(unittest.TestCase):
    def test_signing_selection_is_explicit_and_needs_no_apple_account(self):
        bash = bash_executable()
        if not bash:
            self.skipTest('Bash is required for the signing selection test')
        for mode in ('', 'ad-hoc', 'developer-id', 'unknown'):
            with self.subTest(mode=mode), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary)
                environment_file = root / 'github.env'
                summary = root / 'summary.md'
                environment = dict(os.environ, GITHUB_ENV=environment_file.as_posix(),
                                   GITHUB_STEP_SUMMARY=summary.as_posix(), PENTHARIO_SIGNING_MODE=mode,
                                   PENTHARIO_SIGNING_IDENTITY='synthetic stale identity',
                                   PENTHARIO_NOTARY_PROFILE='synthetic stale profile',
                                   PENTHARIO_NOTARY_KEYCHAIN='synthetic stale keychain')
                result = subprocess.run([bash, str(ROOT / 'tools/select-macos-signing.sh')],
                                        env=environment, capture_output=True, text=True, timeout=15)
                if mode == 'unknown':
                    self.assertNotEqual(result.returncode, 0)
                    self.assertFalse(environment_file.exists())
                elif mode == 'developer-id':
                    self.assertEqual(result.returncode, 0, result.stderr)
                    self.assertFalse(environment_file.exists())
                    self.assertIn('Developer ID', summary.read_text())
                else:
                    self.assertEqual(result.returncode, 0, result.stderr)
                    self.assertEqual(environment_file.read_text().splitlines(), [
                        'PENTHARIO_SIGNING_IDENTITY=', 'PENTHARIO_NOTARY_PROFILE=', 'PENTHARIO_NOTARY_KEYCHAIN='])
                    self.assertIn('without Apple notarization', summary.read_text())
                    self.assertNotIn('synthetic stale', result.stdout)

    def test_workflow_requires_apple_secrets_only_for_opt_in_signing(self):
        workflow = (ROOT / '.github/workflows/macos.yml').read_text(encoding='utf-8')
        self.assertEqual(workflow.count("default: 'ad-hoc'"), 2)
        self.assertIn("if: inputs.signing == 'developer-id'", workflow)
        self.assertNotIn("if: inputs.version != ''", workflow)
        self.assertIn('run: bash tools/select-macos-signing.sh', workflow)
        caller = (ROOT / '.github/workflows/build.yml').read_text(encoding='utf-8')
        self.assertIn("signing: ${{ inputs.macos_signing || vars.MACOS_SIGNING_MODE || 'ad-hoc' }}", caller)

    def test_homebrew_formula_is_shared_by_install_build_and_notices(self):
        workflow = (ROOT / '.github/workflows/macos.yml').read_text(encoding='utf-8')
        self.assertIn('brew install ninja libpq dylibbundler', workflow)
        self.assertIn('"$(brew --prefix libpq)/bin/pg_config" --version', workflow)
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            licenses = root / 'notices'; licenses.mkdir()
            prefixes = {}
            for name in ('libpq', 'openssl@4'):
                prefix = root / name; prefix.mkdir()
                (prefix / 'COPYING').write_text(name + ' license', encoding='utf-8')
                (prefix / 'README.md').write_text('not a license', encoding='utf-8')
                prefixes[name] = prefix
            def brew(arguments, **options):
                if arguments == ['brew', 'deps', '--formula', 'libpq']:
                    return 'openssl@4\n'
                self.assertEqual(arguments[:2], ['brew', '--prefix'])
                return str(prefixes[arguments[2]]) + '\n'
            with patch('subprocess.check_output', side_effect=brew):
                copy_homebrew_notices(licenses)
            for name in prefixes:
                self.assertEqual((licenses / name / 'COPYING').read_text(), name + ' license')
                self.assertFalse((licenses / name / 'README.md').exists())

    def test_custom_keychain_is_used_for_submission(self):
        keychain = Path('temporary signing.keychain-db')
        mocked_run = Mock()
        with patch.dict(notarize_image.__globals__, {'run': mocked_run}):
            notarize_image(Path('penthario.dmg'), 'penthario-notarization', keychain)
        self.assertEqual(mocked_run.call_args_list[0], call([
            'xcrun', 'notarytool', 'submit', Path('penthario.dmg'),
            '--keychain-profile', 'penthario-notarization', '--keychain', keychain, '--wait',
        ]))

    def test_failed_submission_does_not_staple(self):
        mocked_run = Mock(side_effect=subprocess.CalledProcessError(1, 'notarytool'))
        with patch.dict(notarize_image.__globals__, {'run': mocked_run}):
            with self.assertRaises(subprocess.CalledProcessError):
                notarize_image(Path('penthario.dmg'), 'profile', Path('signing.keychain-db'))
        self.assertEqual(mocked_run.call_count, 1)

    def test_cli_preserves_keychain_from_environment_and_override(self):
        environment = {'PENTHARIO_SIGNING_IDENTITY': 'Developer ID: synthetic',
                       'PENTHARIO_NOTARY_PROFILE': 'synthetic-profile',
                       'PENTHARIO_NOTARY_KEYCHAIN': 'temporary keychain-db'}
        mocked_package = Mock()
        arguments = ['--build-dir', '.', '--pg-root', '.']
        with patch.dict(os.environ, environment), patch.dict(main.__globals__, {'package': mocked_package}):
            main(arguments)
            self.assertEqual(mocked_package.call_args.args[3:], (
                environment['PENTHARIO_SIGNING_IDENTITY'], 'synthetic-profile', Path('temporary keychain-db')))
            main(arguments + ['--notary-keychain', 'explicit keychain-db'])
            self.assertEqual(mocked_package.call_args.args[-1], Path('explicit keychain-db'))
            main(arguments + ['--notary-keychain', ''])
            self.assertIsNone(mocked_package.call_args.args[-1])

    def test_workflow_exports_its_temporary_keychain(self):
        workflow = (ROOT / '.github/workflows/macos.yml').read_text(encoding='utf-8')
        self.assertIn('--password "$APPLE_APP_SPECIFIC_PASSWORD" --keychain "$keychain"', workflow)
        self.assertIn('echo "PENTHARIO_NOTARY_KEYCHAIN=$keychain"', workflow)

    def test_build_script_forwards_keychain_without_splitting_spaces(self):
        # Execute the real shell wrapper with synthetic tools: no build, credential
        # access or Apple request. Git Bash permits the same check on Windows.
        bash = bash_executable()
        if not bash:
            self.skipTest('Bash is required for the wrapper forwarding test')
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            binaries = directory / 'bin'
            binaries.mkdir()
            scripts = {
                'uname': '#!/bin/sh\nif [ "$1" = "-s" ]; then echo Darwin; else echo arm64; fi\n',
                'brew': '#!/bin/sh\n[ "$1" = "--prefix" ] && [ "$2" = "libpq" ] || exit 19\necho /synthetic-postgresql\n',
                'cmake': '#!/bin/sh\nexit 0\n',
                'ctest': '#!/bin/sh\nexit 0\n',
                'python3': '#!/bin/sh\nprintf "%s\\0" "$@" > "$SIGNING_CHAIN_LOG"\n',
            }
            for name, script in scripts.items():
                file = binaries / name
                file.write_bytes(script.encode('utf-8'))
                file.chmod(0o755)
            output = directory / 'arguments.bin'
            environment = dict(os.environ, PATH=str(binaries) + os.pathsep + os.environ['PATH'],
                               PGADM_RELEASE_VERSION='', SIGNING_CHAIN_LOG=output.as_posix(),
                               PENTHARIO_SIGNING_IDENTITY='synthetic identity',
                               PENTHARIO_NOTARY_PROFILE='synthetic profile',
                               PENTHARIO_NOTARY_KEYCHAIN='temporary directory/signing keychain-db')
            invocation = [bash, str(ROOT / 'tools/build-macos.sh')]
            if os.name == 'nt':
                # Git's launcher prepends its own tools; prepend fixtures inside
                # Bash after that initialization, with paths passed as arguments.
                invocation = [bash, '-c', 'export PATH="$(cygpath -u "$1"):$PATH"; exec /usr/bin/bash "$2"',
                              'signing-chain', str(binaries), str(ROOT / 'tools/build-macos.sh')]
            result = subprocess.run(invocation, env=environment,
                                    capture_output=True, text=True, timeout=15)
            self.assertEqual(result.returncode, 0, result.stderr)
            arguments = output.read_bytes().decode('utf-8').rstrip('\0').split('\0')
            index = arguments.index('--notary-keychain')
            self.assertEqual(arguments[index + 1], environment['PENTHARIO_NOTARY_KEYCHAIN'])

    def test_distribution_signing_uses_hardened_runtime_and_timestamp(self):
        mocked_run = Mock()
        with patch.dict(sign_code.__globals__, {'run': mocked_run}):
            sign_code(Path('penthario.app'), 'Developer ID Application: Penthario', deep=False)

        mocked_run.assert_called_once_with([
            'codesign', '--force', '--options', 'runtime', '--timestamp',
            '--sign', 'Developer ID Application: Penthario', Path('penthario.app'),
        ])

    def test_local_signing_remains_ad_hoc(self):
        mocked_run = Mock()
        with patch.dict(sign_code.__globals__, {'run': mocked_run}):
            sign_code(Path('penthario'), '', deep=True)

        mocked_run.assert_called_once_with(
            ['codesign', '--force', '--deep', '--sign', '-', Path('penthario')])

    def test_disk_image_signature_uses_timestamp_without_runtime_option(self):
        mocked_run = Mock()
        with patch.dict(sign_code.__globals__, {'run': mocked_run}):
            sign_code(Path('penthario.dmg'), 'Developer ID Application: Penthario',
                      hardened_runtime=False)

        mocked_run.assert_called_once_with([
            'codesign', '--force', '--timestamp', '--sign',
            'Developer ID Application: Penthario', Path('penthario.dmg'),
        ])

    def test_notarization_staples_and_validates_the_image(self):
        mocked_run = Mock()
        with patch.dict(notarize_image.__globals__, {'run': mocked_run}):
            notarize_image(Path('penthario.dmg'), 'penthario-notarization')

        self.assertEqual(mocked_run.call_args_list, [
            call(['xcrun', 'notarytool', 'submit', Path('penthario.dmg'),
                  '--keychain-profile', 'penthario-notarization', '--wait']),
            call(['xcrun', 'stapler', 'staple', Path('penthario.dmg')]),
            call(['xcrun', 'stapler', 'validate', Path('penthario.dmg')]),
        ])

    def test_license_notices_are_moved_out_of_macos_directory(self):
        with tempfile.TemporaryDirectory() as temporary_directory:
            app = Path(temporary_directory) / 'penthario.app'
            binaries = app / 'Contents/MacOS'
            resources = app / 'Contents/Resources'
            binaries.mkdir(parents=True)
            (binaries / 'Lucide-LICENSE.txt').write_text('license')
            (binaries / 'keychain-LICENSE.txt').write_text('copying')
            (binaries / 'penthario').write_text('executable')
            (binaries / 'readme.txt').write_text('other text')

            move_license_notices(app)

            self.assertEqual((resources / 'Lucide-LICENSE.txt').read_text(), 'license')
            self.assertEqual((resources / 'keychain-LICENSE.txt').read_text(), 'copying')
            self.assertTrue((binaries / 'penthario').is_file())
            self.assertTrue((binaries / 'readme.txt').is_file())
            self.assertFalse((binaries / 'Lucide-LICENSE.txt').exists())
            self.assertFalse((binaries / 'keychain-LICENSE.txt').exists())

    def test_bundled_import_is_accepted(self):
        commands = 'cmd LC_LOAD_DYLIB\n cmdsize 88\n name @rpath/libpq.5.dylib (offset 24)\n'
        check_dependencies(Path('penthario'), commands)

    def test_plugin_install_name_is_not_an_import(self):
        # A library ID describes itself, not an imported dependency.
        check_dependencies(Path('libpgclient.dylib'), '''Load command 0
          cmd LC_ID_DYLIB
      cmdsize 184
         name /Users/runner/build/image/penthario.app/Contents/Frameworks/libpgclient.dylib (offset 24)
   time stamp 1 Thu Jan  1 00:00:01 1970
Load command 1
          cmd LC_LOAD_DYLIB
      cmdsize 88
         name @rpath/libpq.5.dylib (offset 24)
Load command 2
          cmd LC_LOAD_DYLIB
      cmdsize 56
         name /usr/lib/libSystem.B.dylib (offset 24)
Load command 3
          cmd LC_LOAD_WEAK_DYLIB
      cmdsize 104
         name /System/Library/Frameworks/AppKit.framework/Versions/C/AppKit (offset 24)
''')

    def test_external_imports_are_rejected(self):
        for command in ('LC_LOAD_DYLIB', 'LC_LOAD_WEAK_DYLIB', 'LC_REEXPORT_DYLIB',
                        'LC_LAZY_LOAD_DYLIB', 'LC_LOAD_UPWARD_DYLIB'):
            for dependency in ('/opt/homebrew/opt/libpq/lib/libpq.5.dylib',
                               '/Users/runner/build ThirdParty/lib/custom.dylib',
                               '/usr/library/not-a-system-library.dylib'):
                with self.subTest(command=command, dependency=dependency):
                    # No ID: an executable's first library entry must still be checked.
                    commands = f'Load command 0\n cmd {command}\n cmdsize 128\n name {dependency} (offset 24)\n'
                    with self.assertRaisesRegex(ValueError, 'External dependency'):
                        check_dependencies(Path('penthario'), commands)

    def test_import_matching_the_install_name_is_still_checked(self):
        commands = '''Load command 0
          cmd LC_ID_DYLIB
      cmdsize 80
         name /opt/homebrew/lib/other.dylib (offset 24)
Load command 1
          cmd LC_LOAD_DYLIB
      cmdsize 80
         name /opt/homebrew/lib/other.dylib (offset 24)
'''
        with self.assertRaisesRegex(ValueError, 'External dependency'):
            check_dependencies(Path('other.dylib'), commands)


if __name__ == '__main__':
    unittest.main()
