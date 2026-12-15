"""Upload through the unmodified UF2 converter to one validated volume."""

import argparse
import os
from pathlib import Path
import subprocess
import sys
import time


def removable_drives():
    """Enumerate Windows removable drives without requiring WMIC."""
    import ctypes

    kernel = ctypes.windll.kernel32
    drives = kernel.GetLogicalDrives()
    for index, letter in enumerate('ABCDEFGHIJKLMNOPQRSTUVWXYZ'):
        root = letter + ':\\'
        if drives & (1 << index) and kernel.GetDriveTypeW(root) == 2:  # DRIVE_REMOVABLE
            yield Path(root)


def wait_for_volume(board_id, drives):
    """Windows can list a drive before INFO_UF2.TXT is readable."""
    deadline = time.monotonic() + 10
    while True:
        matches = []
        details = []
        for drive in drives():
            try:
                with (drive / 'INFO_UF2.TXT').open(encoding='utf-8') as info:
                    found = next((line.partition(':')[2].strip() for line in info
                                  if line.startswith('Board-ID:')), None)
            except (OSError, UnicodeError) as error:
                details.append(f'{drive} {error}')
                continue
            if found == board_id:
                matches.append(drive)
            else:
                details.append(f'{drive} Board-ID {found or "missing"}')
        if len(matches) == 1:
            return str(matches[0])
        if matches:
            raise ValueError(f'Multiple drives match {board_id}. Connect only one matching board')
        if time.monotonic() >= deadline:
            reason = '; '.join(details) or 'no candidate drives detected'
            raise ValueError(f'Timed out waiting for {board_id}. Checked: {reason}')
        time.sleep(0.2)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--volume', required=True, help='mounted UF2 volume')
    parser.add_argument('--board-id', help='TinyUF2 Board-ID for the Windows UF2_Board port')
    parser.add_argument('--family', required=True, help='UF2 family ID')
    parser.add_argument('--base', required=True, help='application flash address')
    parser.add_argument('input', help='compiled BIN file')
    args = parser.parse_args(argv)

    volume_name = args.volume
    # The UF2_Board port supplies neither a serial port nor a drive letter.
    if volume_name == 'UF2_Board' and sys.platform == 'win32':
        if not args.board_id:
            parser.error('UF2_Board requires a TinyUF2 Board-ID')
        try:
            volume_name = wait_for_volume(args.board_id, removable_drives)
        except ValueError as error:
            parser.error(f'{error}. Double-click RESET to enter the bootloader.')
    if os.name == 'nt':
        drive, tail = os.path.splitdrive(volume_name)
        if drive and not tail:
            # Arduino accepts D: as a port; use its root, not its current folder.
            volume_name += os.sep
    try:
        volume = Path(volume_name).resolve()
        if not os.path.ismount(volume) or not (volume / 'INFO_UF2.TXT').is_file():
            parser.error(f'Not a mounted UF2 volume: {volume}. Enter the bootloader '
                         'and select its mounted volume.')
    except OSError as error:
        parser.error(f'Cannot access UF2 volume: {error}')

    # Conversion-only mode writes exclusively to the explicitly selected volume.
    return subprocess.run([
        sys.executable, '-I', str(Path(__file__).with_name('uf2conv.py')),
        '-c', '-f', args.family, '-b', args.base,
        '-o', str(volume / 'NEW.UF2'), args.input,
    ]).returncode


if __name__ == '__main__':
    sys.exit(main())
