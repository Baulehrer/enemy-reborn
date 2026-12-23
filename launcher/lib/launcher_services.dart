import 'dart:async';
import 'dart:convert';
import 'dart:io';

const launcherSettingsSchemaVersion = 1;

class LauncherSettings {
  const LauncherSettings({
    this.target = 'enemy1',
    this.language = 'de',
    this.display = 'Fullscreen',
    this.aspect = '4:3',
    this.pixels = 'Original',
    this.control = 'Keyboard',
  });

  final String target;
  final String language;
  final String display;
  final String aspect;
  final String pixels;
  final String control;

  Map<String, Object> toJson() => {
    'schema_version': launcherSettingsSchemaVersion,
    'target': target,
    'language': language,
    'display': display,
    'aspect': aspect,
    'pixels': pixels,
    'control': control,
  };

  static LauncherSettings fromJson(Object? value) {
    if (value is! Map<String, dynamic>) return const LauncherSettings();
    if (value['schema_version'] case final Object schema
        when schema != launcherSettingsSchemaVersion) {
      return const LauncherSettings();
    }

    String allowed(String key, List<String> values, String fallback) {
      final candidate = value[key];
      return candidate is String && values.contains(candidate)
          ? candidate
          : fallback;
    }

    final legacyPixels = switch (value['pixels']) {
      'Sharp' => 'Original',
      'Smooth' => 'Enhanced',
      'CRT' => 'Retro',
      final String pixels => pixels,
      _ => 'Original',
    };

    return LauncherSettings(
      target: allowed('target', const ['enemy1', 'enemy2', 'intro'], 'enemy1'),
      language: allowed('language', const ['de', 'en'], 'de'),
      display: allowed('display', const ['Fullscreen', 'Window'], 'Fullscreen'),
      aspect: allowed('aspect', const ['4:3', 'Pixel', 'Stretch'], '4:3'),
      pixels:
          const [
            'Original',
            'Retro',
            'Retro Plus',
            'Enhanced',
            'Enhanced Plus',
          ].contains(legacyPixels)
          ? legacyPixels
          : 'Original',
      control: allowed('control', const [
        'Keyboard',
        'Gamepad',
        'Joystick',
      ], 'Keyboard'),
    );
  }
}

class LauncherSettingsStore {
  LauncherSettingsStore(this.file);

  final File file;

  Future<LauncherSettings> load() async {
    if (!await file.exists()) return const LauncherSettings();
    try {
      return LauncherSettings.fromJson(jsonDecode(await file.readAsString()));
    } on Object {
      return const LauncherSettings();
    }
  }

  Future<void> save(LauncherSettings settings) async {
    saveSync(settings);
  }

  void saveSync(LauncherSettings settings) {
    file.parent.createSync(recursive: true);
    final temporary = File('${file.path}.tmp');
    final backup = File('${file.path}.bak');
    const encoder = JsonEncoder.withIndent('  ');
    temporary.writeAsStringSync(
      '${encoder.convert(settings.toJson())}\n',
      flush: true,
    );

    try {
      if (backup.existsSync()) backup.deleteSync();
      if (file.existsSync()) file.renameSync(backup.path);
      temporary.renameSync(file.path);
      if (backup.existsSync()) backup.deleteSync();
    } on Object {
      if (temporary.existsSync()) temporary.deleteSync();
      if (!file.existsSync() && backup.existsSync()) {
        backup.renameSync(file.path);
      }
      rethrow;
    }
  }

  Future<void> reset() async {
    for (final candidate in [
      file,
      File('${file.path}.tmp'),
      File('${file.path}.bak'),
    ]) {
      if (await candidate.exists()) await candidate.delete();
    }
  }
}

class RuntimeConfigRequest {
  const RuntimeConfigRequest({
    required this.root,
    required this.userDataRoot,
    required this.baseConfig,
    required this.targetId,
    required this.game,
    required this.language,
    required this.mode,
    required this.display,
    required this.aspect,
    required this.pixels,
    required this.control,
  });

  final Directory root;
  final Directory userDataRoot;
  final File baseConfig;
  final String targetId;
  final String game;
  final String language;
  final String mode;
  final String display;
  final String aspect;
  final String pixels;
  final String control;
}

class RuntimeConfigBuilder {
  const RuntimeConfigBuilder();

  Future<File> write(RuntimeConfigRequest request) async {
    final runtimeDir = Directory(
      '${request.userDataRoot.path}${Platform.pathSeparator}work${Platform.pathSeparator}launcher-runtime',
    );
    final logDir = Directory(
      '${request.userDataRoot.path}${Platform.pathSeparator}output${Platform.pathSeparator}logs',
    );
    final screenshotDir = Directory(
      '${request.userDataRoot.path}${Platform.pathSeparator}output${Platform.pathSeparator}screenshots',
    );
    final stateDir = Directory(
      '${request.userDataRoot.path}${Platform.pathSeparator}output${Platform.pathSeparator}states',
    );
    await Future.wait([
      runtimeDir.create(recursive: true),
      logDir.create(recursive: true),
      screenshotDir.create(recursive: true),
      stateDir.create(recursive: true),
    ]);

    final baseText = await request.baseConfig.readAsString();
    final baseValues = readValues(baseText);
    final values = <String, String>{
      ...absoluteRuntimePaths(request.root, baseValues),
      'video_sync': '0',
      'zoom': 'auto',
      'uaelogfile': fsUaePath(
        File(
          '${logDir.path}${Platform.pathSeparator}tempestreborn_runtime_${request.targetId}.log',
        ),
      ),
      'screenshots_output_dir': fsUaePath(screenshotDir),
      'screenshots_output_prefix': 'tempestreborn_runtime_${request.targetId}_',
      'state_dir': fsUaePath(stateDir),
      'logs_dir': fsUaePath(logDir),
      'enemy_launcher_runtime': '1',
      'enemy_target': request.game,
      'enemy_language': request.language,
      'enemy_mode': request.mode,
      'enemy_display': request.display.toLowerCase(),
      'enemy_aspect': request.aspect.toLowerCase(),
      'enemy_pixels': request.pixels.toLowerCase().replaceAll(' ', '_'),
      'enemy_control': request.control.toLowerCase(),
      ...displayOverrides(request.display),
      ...aspectOverrides(request.aspect),
      ...pixelOverrides(request.pixels),
      ...controlOverrides(request.control),
    };

    final output = File(
      '${runtimeDir.path}${Platform.pathSeparator}tempestreborn_runtime_${request.targetId}.fs-uae',
    );
    await output.writeAsString(upsert(baseText, values), flush: true);
    return output;
  }

  static Map<String, String> readValues(String config) {
    final values = <String, String>{};
    for (final line in config.split('\n')) {
      final trimmed = line.trim();
      if (trimmed.isEmpty ||
          trimmed.startsWith('#') ||
          trimmed.startsWith(';') ||
          trimmed.startsWith('[')) {
        continue;
      }
      final equals = trimmed.indexOf('=');
      if (equals <= 0) continue;
      values[trimmed.substring(0, equals).trim()] = trimmed
          .substring(equals + 1)
          .trim();
    }
    return values;
  }

  static File configPath(Directory root, String value) {
    final expanded = value.replaceAll('/', Platform.pathSeparator);
    if (File(expanded).isAbsolute) return File(expanded);
    return File('${root.path}${Platform.pathSeparator}$expanded');
  }

  static Map<String, String> absoluteRuntimePaths(
    Directory root,
    Map<String, String> baseValues,
  ) {
    final values = <String, String>{};
    for (final key in const [
      'data_dir',
      'kickstart_file',
      'kickstart_ext_file',
      'floppy_drive_0',
      'floppy_drive_1',
      'floppy_drive_2',
      'floppy_drive_3',
    ]) {
      final value = baseValues[key]?.trim();
      if (value == null || value.isEmpty) continue;
      values[key] = fsUaePath(configPath(root, value));
    }
    return values;
  }

  static String fsUaePath(FileSystemEntity entity) =>
      entity.absolute.path.replaceAll(r'\', '/');

  static Map<String, String> displayOverrides(String display) =>
      display == 'Window'
      ? {'fullscreen': '0', 'window_width': '960', 'window_height': '720'}
      : {'fullscreen': '1'};

  static Map<String, String> aspectOverrides(String aspect) => switch (aspect) {
    'Stretch' => {
      'keep_aspect': '0',
      'stretch': '1',
      'enemy_viewport': 'stretch',
    },
    'Pixel' => {
      'keep_aspect': '1',
      'stretch': '0',
      'enemy_viewport': 'integer',
    },
    _ => {'keep_aspect': '1', 'stretch': '0', 'enemy_viewport': '4_3'},
  };

  static Map<String, String> pixelOverrides(String pixels) => switch (pixels) {
    'Retro' => _filter('crt-hyllian', 'crt_hyllian'),
    'Retro Plus' => _filter('crt-lottes', 'crt_lottes'),
    'Enhanced' => _filter('scalefx', 'scalefx'),
    'Enhanced Plus' => _filter('scale4xhq', 'scale4xhq'),
    _ => {
      'texture_filter': 'nearest',
      'smoothing': '0',
      'scanlines': '0',
      'enemy_filter': 'original',
    },
  };

  static Map<String, String> _filter(String shader, String name) => {
    'texture_filter': 'nearest',
    'smoothing': '0',
    'scanlines': '0',
    'shader': shader,
    'enemy_filter': name,
  };

  static Map<String, String> controlOverrides(String control) =>
      switch (control) {
        'Gamepad' => {
          'joystick_port_0': 'mouse',
          'joystick_port_0_mode': 'mouse',
          'joystick_port_1': 'auto',
          'joystick_port_1_mode': 'joystick',
          'joystick_port_1_primary': '1',
          'joystick_port_1_secondary': '1',
          'joystick_port_1_tertiary': '1',
          'joystick_port_1_left_shoulder': 'action_key_p',
          'joystick_port_1_right_shoulder': 'action_key_help',
          'joystick_port_1_left_trigger': 'action_key_r',
          'joystick_port_1_right_trigger': 'action_key_r',
          'joystick_port_1_select_button': 'action_key_r',
          'keyboard_key_h': 'action_key_help',
        },
        'Joystick' => {
          'joystick_port_0': 'mouse',
          'joystick_port_0_mode': 'mouse',
          'joystick_port_1': 'auto',
          'joystick_port_1_mode': 'joystick',
          'keyboard_key_h': 'action_key_help',
        },
        _ => {
          'joystick_port_0': 'mouse',
          'joystick_port_0_mode': 'mouse',
          'joystick_port_1': 'keyboard',
          'joystick_port_1_mode': 'joystick',
          'keyboard_key_h': 'action_key_help',
        },
      };

  static String upsert(String config, Map<String, String> values) {
    final pending = Map<String, String>.of(values);
    final output = <String>[];
    for (final line in config.split('\n')) {
      final trimmed = line.trim();
      final equals = trimmed.indexOf('=');
      if (equals > 0 && !trimmed.startsWith('#') && !trimmed.startsWith(';')) {
        final key = trimmed.substring(0, equals).trim();
        final replacement = pending.remove(key);
        if (replacement != null) {
          output.add('$key = $replacement');
          continue;
        }
      }
      output.add(line);
    }
    if (pending.isNotEmpty) {
      output.add('');
      output.add('; Generated by Enemy: Tempest Reborn launcher');
      for (final entry in pending.entries) {
        output.add('${entry.key} = ${entry.value}');
      }
    }
    return output.join('\n');
  }
}

enum EmulatorPhase { idle, starting, running, exited, failed }

class EmulatorProcessState {
  const EmulatorProcessState(
    this.phase, {
    this.pid,
    this.exitCode,
    this.message,
  });

  final EmulatorPhase phase;
  final int? pid;
  final int? exitCode;
  final String? message;
}

typedef ProcessStartCallback =
    Future<Process> Function(
      String executable,
      List<String> arguments, {
      String? workingDirectory,
      ProcessStartMode mode,
    });

class EmulatorProcessController {
  EmulatorProcessController({ProcessStartCallback? startProcess})
    : _startProcess = startProcess ?? Process.start;

  final ProcessStartCallback _startProcess;
  final StreamController<EmulatorProcessState> _states =
      StreamController<EmulatorProcessState>.broadcast();
  final List<String> _outputTail = [];
  Process? _process;
  EmulatorProcessState _state = const EmulatorProcessState(EmulatorPhase.idle);

  Stream<EmulatorProcessState> get states => _states.stream;
  EmulatorProcessState get state => _state;
  bool get isRunning => _process != null;
  int? get pid => _process?.pid;
  List<String> get outputTail => List.unmodifiable(_outputTail);

  Future<int> start(
    String executable,
    List<String> arguments, {
    required String workingDirectory,
  }) async {
    if (_process != null ||
        _state.phase == EmulatorPhase.starting ||
        _state.phase == EmulatorPhase.running) {
      throw StateError('FS-UAE is already running');
    }
    _outputTail.clear();
    _emit(const EmulatorProcessState(EmulatorPhase.starting));
    try {
      final process = await _startProcess(
        executable,
        arguments,
        workingDirectory: workingDirectory,
        mode: ProcessStartMode.normal,
      );
      _process = process;
      _emit(EmulatorProcessState(EmulatorPhase.running, pid: process.pid));
      final outputSubscriptions = [
        process.stdout
            .transform(utf8.decoder)
            .transform(const LineSplitter())
            .listen(_recordLine),
        process.stderr
            .transform(utf8.decoder)
            .transform(const LineSplitter())
            .listen(_recordLine),
      ];
      final exitCode = await process.exitCode;
      await Future.wait(
        outputSubscriptions.map(
          (subscription) => subscription.asFuture<void>(),
        ),
      );
      _process = null;
      _emit(EmulatorProcessState(EmulatorPhase.exited, exitCode: exitCode));
      return exitCode;
    } on Object catch (error) {
      _process = null;
      _emit(EmulatorProcessState(EmulatorPhase.failed, message: '$error'));
      rethrow;
    }
  }

  bool stop() => _process?.kill() ?? false;

  void resetToIdle() {
    if (_process == null) _emit(const EmulatorProcessState(EmulatorPhase.idle));
  }

  Future<void> dispose() async {
    await _states.close();
  }

  void _recordLine(String line) {
    if (line.trim().isEmpty) return;
    _outputTail.add(line);
    if (_outputTail.length > 80) _outputTail.removeAt(0);
  }

  void _emit(EmulatorProcessState state) {
    _state = state;
    if (!_states.isClosed) _states.add(state);
  }
}

class PreflightIssue {
  const PreflightIssue(this.code, this.detail);

  final String code;
  final String detail;
}

class ReleasePreflight {
  const ReleasePreflight();

  Future<List<PreflightIssue>> check({
    required Directory root,
    required File baseConfig,
    required String fsUae,
  }) async {
    final issues = <PreflightIssue>[];
    if (!await commandExists(fsUae)) {
      issues.add(PreflightIssue('fs_uae_missing', fsUae));
    }
    if (!await baseConfig.exists()) {
      issues.add(PreflightIssue('base_profile_missing', baseConfig.path));
      return issues;
    }
    late final Map<String, String> config;
    try {
      config = RuntimeConfigBuilder.readValues(await baseConfig.readAsString());
    } on Object catch (error) {
      issues.add(PreflightIssue('base_profile_unreadable', '$error'));
      return issues;
    }
    for (final key in const [
      'data_dir',
      'kickstart_file',
      'kickstart_ext_file',
      'floppy_drive_0',
      'floppy_drive_1',
    ]) {
      final value = config[key]?.trim();
      if (value == null || value.isEmpty) {
        issues.add(PreflightIssue('runtime_path_missing', key));
      } else if (await FileSystemEntity.type(
            RuntimeConfigBuilder.configPath(root, value).path,
          ) ==
          FileSystemEntityType.notFound) {
        issues.add(PreflightIssue('runtime_file_missing', '$key=$value'));
      }
    }
    return issues;
  }

  Future<bool> commandExists(String command) async {
    try {
      if (command.contains(Platform.pathSeparator)) {
        return File(command).exists();
      }
      final finder = Platform.isWindows ? 'where' : 'which';
      return (await Process.run(finder, [command])).exitCode == 0;
    } on Object {
      return false;
    }
  }
}

class PackageIntegrityResult {
  const PackageIntegrityResult({
    required this.available,
    required this.passed,
    required this.message,
  });

  final bool available;
  final bool passed;
  final String message;
}

class PackageIntegrityVerifier {
  const PackageIntegrityVerifier();

  Future<PackageIntegrityResult> verify(Directory root) async {
    final manifest = File(
      '${root.path}${Platform.pathSeparator}PACKAGE_CONTENTS.sha256',
    );
    if (!await manifest.exists()) {
      return const PackageIntegrityResult(
        available: false,
        passed: false,
        message: 'No package manifest (development tree)',
      );
    }

    try {
      late final ProcessResult result;
      if (Platform.isWindows) {
        const script = r'''
$failed = 0
Get-Content -LiteralPath $args[0] | ForEach-Object {
  if ($_ -match '^([0-9a-fA-F]{64})  (.+)$') {
    $path = Join-Path $args[1] $Matches[2]
    if (!(Test-Path -LiteralPath $path) -or
        (Get-FileHash -Algorithm SHA256 -LiteralPath $path).Hash -ne $Matches[1]) {
      $failed = 1
    }
  } else { $failed = 1 }
}
exit $failed
''';
        result = await Process.run('powershell.exe', [
          '-NoProfile',
          '-NonInteractive',
          '-Command',
          script,
          manifest.path,
          root.path,
        ]);
      } else if (Platform.isMacOS) {
        result = await Process.run('shasum', [
          '-a',
          '256',
          '-c',
          manifest.path,
        ], workingDirectory: root.path);
      } else {
        result = await Process.run('sha256sum', [
          '-c',
          manifest.path,
        ], workingDirectory: root.path);
      }
      return PackageIntegrityResult(
        available: true,
        passed: result.exitCode == 0,
        message: result.exitCode == 0
            ? 'All packaged files match the manifest'
            : 'Package verification failed (exit ${result.exitCode})',
      );
    } on Object catch (error) {
      return PackageIntegrityResult(
        available: true,
        passed: false,
        message: 'Package verification could not run: $error',
      );
    }
  }
}
