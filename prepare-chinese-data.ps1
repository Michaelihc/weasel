# Adapt the downloaded presets before packaging. User overrides stay separate.
$ErrorActionPreference = 'Stop'
$data = Join-Path $PSScriptRoot 'output\data'
$utf8 = [Text.UTF8Encoding]::new($false)
foreach ($file in Get-ChildItem -LiteralPath $data -File -Filter '*.schema.yaml') {
  $source = [IO.File]::ReadAllText($file.FullName)
  # Keep the reset entry in its original slot. Derived schemas patch switches
  # by numeric index, while the switcher only offers options with state labels.
  $result = $source -replace '(?m)^(  - name: ascii_mode\r?\n    reset: 0\r?\n)    states: [^\n]*\n(?:    abbrev: [^\n]*\n)?', '$1'
  if ($result -ne $source) { [IO.File]::WriteAllText($file.FullName, $result, $utf8) }
}
$bindings = Join-Path $data 'key_bindings.yaml'
$text = [IO.File]::ReadAllText($bindings) -replace '(?m)^ +- \{ [^\n]*toggle: ascii_mode \}\r?\n', ''
[IO.File]::WriteAllText($bindings, $text, $utf8)
$defaults = Join-Path $data 'default.yaml'
$text = [IO.File]::ReadAllText($defaults) -replace '(?m)^(    (?:Shift_L|Shift_R|Caps_Lock|Eisu_toggle): )\w+', '${1}noop'
[IO.File]::WriteAllText($defaults, $text, $utf8)
