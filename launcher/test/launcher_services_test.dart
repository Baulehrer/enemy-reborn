import 'dart:io';

import 'package:enemy_tempest_reborn_launcher/launcher_services.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  late Directory temporaryRoot;

  setUp(() async {
    temporaryRoot = await Directory.systemTemp.createTemp(
      'enemy tempest reborn services ',
    );
  });

  tearDown(() async {
    if (await temporaryRoot.exists()) {
      await temporaryRoot.delete(recursive: true);
    }
  });

  test('settings migrate legacy values and reject unknown schema', () {
    final migrated = LauncherSettings.fromJson({
      'target': 'enemy2',
      'language': 'en',
      'pixels': 'CRT',
      'control': 'Gamepad',
    });
    expect(migrated.target, 'enemy2');
    expect(migrated.language, 'en');
    expect(migrated.pixels, 'Retro');
    expect(migrated.control, 'Gamepad');

    final rejected = LauncherSettings.fromJson({
      'schema_version': 99,
      'target': 'enemy2',
    });
    expect(rejected.target, 'enemy1');
  });

  test(
    'settings store overwrites atomically and resets all sidecars',
    () async {
      final file = File('${temporaryRoot.path}/settings.json');
      final store = LauncherSettingsStore(file);
      await store.save(const LauncherSettings(language: 'de'));
      await store.save(
        const LauncherSettings(language: 'en', pixels: 'Enhanced'),
      );

      final loaded = await store.load();
      expect(loaded.language, 'en');
      expect(loaded.pixels, 'Enhanced');
      expect(await File('${file.path}.tmp').exists(), isFalse);
      expect(await File('${file.path}.bak').exists(), isFalse);

      await store.reset();
      expect(await file.exists(), isFalse);
    },
  );

  test(
    'runtime config uses absolute paths and replaces options once',
    () async {
      final project = Directory('${temporaryRoot.path}/package root');
      final userData = Directory('${temporaryRoot.path}/user data');
      await project.create(recursive: true);
      final base = File('${project.path}/base.fs-uae');
      await base.writeAsString('''
[fs-uae]
kickstart_file = roms/aros.bin
floppy_drive_0 = disks/a.adf
fullscreen = 1
shader = old
''');

      final generated = await const RuntimeConfigBuilder().write(
        RuntimeConfigRequest(
          root: project,
          userDataRoot: userData,
          baseConfig: base,
          targetId: 'enemy1_en',
          game: 'enemy1',
          language: 'en',
          mode: 'game',
          display: 'Window',
          aspect: 'Pixel',
          pixels: 'Retro',
          control: 'Gamepad',
        ),
      );
      final text = await generated.readAsString();
      expect(text, contains('fullscreen = 0'));
      expect(text, contains('shader = crt-hyllian'));
      expect(text, contains('enemy_viewport = integer'));
      expect(text, contains('enemy_control = gamepad'));
      expect(text, contains(project.absolute.path.replaceAll(r'\', '/')));
      expect(
        RegExp(r'^fullscreen = ', multiLine: true).allMatches(text),
        hasLength(1),
      );
      expect(
        RegExp(r'^shader = ', multiLine: true).allMatches(text),
        hasLength(1),
      );
    },
  );

  test(
    'preflight reports missing runtime files and passes a complete tree',
    () async {
      final project = Directory('${temporaryRoot.path}/project');
      await project.create(recursive: true);
      final executable = File('${project.path}/bin/fs-uae');
      await executable.parent.create(recursive: true);
      await executable.writeAsString('fake');
      final base = File('${project.path}/profile.fs-uae');
      await base.writeAsString('''
data_dir = data
kickstart_file = roms/base.bin
kickstart_ext_file = roms/ext.bin
floppy_drive_0 = disks/a.adf
floppy_drive_1 = disks/b.adf
''');

      final first = await const ReleasePreflight().check(
        root: project,
        baseConfig: base,
        fsUae: executable.path,
      );
      expect(
        first.map((issue) => issue.code),
        contains('runtime_file_missing'),
      );

      for (final relative in const [
        'data/.keep',
        'roms/base.bin',
        'roms/ext.bin',
        'disks/a.adf',
        'disks/b.adf',
      ]) {
        final file = File('${project.path}/$relative');
        await file.parent.create(recursive: true);
        await file.writeAsString('test');
      }
      final second = await const ReleasePreflight().check(
        root: project,
        baseConfig: base,
        fsUae: executable.path,
      );
      expect(second, isEmpty);
    },
  );

  test('process controller exposes lifecycle, output and exit code', () async {
    Future<Process> fakeStarter(
      String executable,
      List<String> arguments, {
      String? workingDirectory,
      ProcessStartMode mode = ProcessStartMode.normal,
    }) {
      if (Platform.isWindows) {
        return Process.start('cmd', ['/c', 'echo ready & exit /b 7']);
      }
      return Process.start('sh', ['-c', 'printf "ready\\n"; exit 7']);
    }

    final controller = EmulatorProcessController(startProcess: fakeStarter);
    final phases = <EmulatorPhase>[];
    final subscription = controller.states.listen(
      (state) => phases.add(state.phase),
    );
    final exitCode = await controller.start(
      'ignored',
      const [],
      workingDirectory: temporaryRoot.path,
    );
    await Future<void>.delayed(Duration.zero);

    expect(exitCode, 7);
    expect(phases, [
      EmulatorPhase.starting,
      EmulatorPhase.running,
      EmulatorPhase.exited,
    ]);
    expect(controller.outputTail, contains('ready'));
    expect(controller.isRunning, isFalse);
    await subscription.cancel();
    await controller.dispose();
  });

  test('package integrity verifier detects valid and changed files', () async {
    final package = Directory('${temporaryRoot.path}/package');
    await package.create();
    final payload = File('${package.path}/data.txt');
    await payload.writeAsString('hello\n');
    await File('${package.path}/PACKAGE_CONTENTS.sha256').writeAsString(
      '5891b5b522d5df086d0ff0b110fbd9d21bb4fc7163af34d08286a2e846f6be03  data.txt\n',
    );

    final valid = await const PackageIntegrityVerifier().verify(package);
    expect(valid.available, isTrue);
    expect(valid.passed, isTrue);

    await payload.writeAsString('changed\n');
    final changed = await const PackageIntegrityVerifier().verify(package);
    expect(changed.available, isTrue);
    expect(changed.passed, isFalse);
  });
}
