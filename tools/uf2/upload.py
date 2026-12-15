"""Upload through the unmodified UF2 converter to one validated volume."""

import argparse
import os
from pathlib import Path
import subprocess
import sys


def removable_drives():
    """Enumerate Windows removable drives without requiring WMIC."""
    import ctypes

    kernel = ctypes.windll.kernel32
    drives = kernel.GetLogicalDrives()
    for index, letter in enumerate('ABCDEFGHIJKLMNOPQRSTUVWXYZ'):
        root = letter + ':\\'
        if drives & (1 << index) and kernel.GetDriveTypeW(root) == 2:  # DRIVE_REMOVABLE
            yield Path(root)


def matches_board(volume, board_id):
    try:
        with (volume / 'INFO_UF2.TXT').open(encoding='utf-8') as info:
            for line in info:
                if line.startswith('Board-ID:'):
                    return line.partition(':')[2].strip() == board_id
    except (OSError, UnicodeError):
        pass
    return False


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--volume', required=True, help='mounted UF2 volume')
    parser.add_argument('--board-id', help='TinyUF2 Board-ID for the Windows UF2_Board port')
    parser.add_argument('--family', required=True, help='UF2 family ID')
    parser.add_argument('--base', required=True, help='application flash address')
    parser.add_argument('input', help='compiled BIN file')
    args = parser.parse_args(argv)

    volume_name = args.volume
    # The IDE 1.x UF2_Board port carries no drive letter. Never guess from a
    # COM port, a missing path or just the family ID (shared by both Metros).
    if volume_name == 'UF2_Board' and sys.platform == 'win32':
        if not args.board_id:
            parser.error('UF2_Board requires a TinyUF2 Board-ID')
        matches = [drive for drive in removable_drives() if matches_board(drive, args.board_id)]
        if len(matches) != 1:
            parser.error(f'Found {len(matches)} drives for {args.board_id}. '
                         'Mount exactly one matching board in bootloader mode.')
        volume_name = str(matches[0])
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
