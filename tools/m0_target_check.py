"""M0 target-level verification via pyocd (verification helper only; build/flash stay with Keil).

Checks:
1) debugger can set a breakpoint at main() and halt there after reset
2) firmware drives LD1 (PB0) -> GPIOB ODR bit0 toggles over time
3) prints core state snapshots for the log

Does not flash anything. Target is resumed on exit.
Run: python m0_target_check.py <axf> <out.txt>
"""
import sys
import time

from elftools.elf.elffile import ELFFile
from pyocd.core.helpers import ConnectHelper

GPIOB_ODR = 0x58020414  # GPIOB base 0x58020400 + ODR offset 0x14


def symbol_addr(axf_path, name):
    with open(axf_path, 'rb') as f:
        elf = ELFFile(f)
        symtab = elf.get_section_by_name('.symtab')
        for sym in symtab.iter_symbols():
            if sym.name == name:
                return sym['st_value']
    raise RuntimeError(f'symbol {name} not found in {axf_path}')


def wait_halted(target, timeout=5.0):
    deadline = time.time() + timeout
    while time.time() < deadline:
        if target.is_halted():
            return True
        time.sleep(0.02)
    return False


def main():
    axf, out_path = sys.argv[1], sys.argv[2]
    lines = []

    def log(msg):
        print(msg)
        lines.append(msg)

    main_addr = symbol_addr(axf, 'main')
    main_bp = main_addr & ~1  # Cortex-M breakpoint comparators use aligned address
    log(f'ELF main() address = 0x{main_addr:08x} (breakpoint at 0x{main_bp:08x})')

    session = ConnectHelper.session_with_chosen_probe(
        target_override='stm32h723xx',
        options={
            'frequency': 2_000_000,
            'connect_mode': 'halt',
            'resume_on_disconnect': True,
        },
    )
    with session:
        target = session.target
        log(f'target state after connect: {target.get_state()}')

        # 1) breakpoint at main -> reset -> run -> expect halt at main
        target.set_breakpoint(main_bp)
        target.reset_and_halt()
        target.resume()
        halted = wait_halted(target, 5.0)
        pc = target.read_core_register('pc') if halted else 0
        log(f'after reset+run: halted={halted} state={target.get_state()} '
            f'pc=0x{pc:08x}')
        bp_ok = halted and (pc & ~1) == main_bp
        target.remove_breakpoint(main_bp)

        # 2) let firmware run, sample the LED pin several times (LED toggles every 500 ms)
        samples = []
        for _ in range(6):
            target.resume()
            time.sleep(0.20)
            target.halt()
            samples.append(target.read32(GPIOB_ODR) & 1)
        pc2 = target.read_core_register('pc')
        log(f'PB0 samples while running: {samples}')
        log(f'while running: pc=0x{pc2:08x} (inside firmware loop, not at main)')
        led_toggles = (0 in samples) and (1 in samples)

        # finish: make sure the core is running again
        target.resume()
        time.sleep(0.2)
        running = target.is_running()
        log(f'after final resume: running={running}')

        log('')
        log(f'RESULT breakpoint_at_main = {bp_ok}')
        log(f'RESULT led_pin_toggles   = {led_toggles}')
        log(f'RESULT core_left_running = {running}')

    ok = bp_ok and led_toggles and running
    with open(out_path, 'w', encoding='utf-8') as f:
        f.write('\n'.join(lines) + '\n')
    return 0 if ok else 1


if __name__ == '__main__':
    raise SystemExit(main())
