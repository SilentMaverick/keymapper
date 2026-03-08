# keymapper (C++)

A simple command-line key remapper for Linux/X11 using `xmodmap`.

## Features

- Save remapping rules (`from_keycode -> to_keysym`) so they can be reapplied later.
- Backup the original keyboard map.
- Restore the original keyboard map at any time.

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Usage

```bash
./build/keymapper paths
./build/keymapper backup
./build/keymapper set 66 Escape
./build/keymapper apply
./build/keymapper list
./build/keymapper remove 66
./build/keymapper restore
```

## Notes

- Requires `xmodmap` and an X11 session.
- Rules are stored in `~/.keymapper/rules.conf`.
- Backup is stored in `~/.keymapper/original.xmodmap`.
