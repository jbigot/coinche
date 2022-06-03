
def ufmt(num, binary=True):
    THSD = 1024.0 if binary else 1000.0
    YOTTA = "Yi" if binary else "Y"
    if binary:
        UNITS = ["", "ki", "Mi", "Gi", "Ti", "Pi", "Ei", "Zi"]
    else:
        UNITS = ["", "k", "M", "G", "T", "P", "E", "Z"]

    for unit in UNITS:
        if abs(num) < THSD:
            return f"{num:.3g}{unit}"
        num /= THSD
    return f"{num:.3g}{YOTTA}"


def updiv(val, div):
    return int(val+div-1)//int(div)


def lmul(val, mul):
    return updiv(val, mul)*int(mul)


def hmul(val, mul):
    return int(int(val) // int(mul))*int(mul)


def hviz(hand, pl=''):
    hand = hand.view(4, 8)
    val = 0
    CVAL = [0, 0, 0, 2, 3, 4, 10, 11]
    AVAL = [0, 0, 14, 20, 3, 4, 10, 11]
    for sid, snam in enumerate(['AA', 'C1', 'C2', 'C3']):
        if sid == 0:
            print(pl, end='')
        else:
            print(' '*len(pl), end='')
        print(f"{snam}: |", end='')
        for hid, hnam in enumerate(["7", "8", "9", "J", "Q", "K", "T", "A"]):
            if hand[sid][hid] > .5:
                print(f" {hnam} |", end='')
                if sid == 0:
                    val += AVAL[hid]
                else:
                    val += CVAL[hid]
            else:
                print(f"   |", end='')
        print()
    return val


def cviz(card):
    card = card.view(4, 8)
    for sid, snam in enumerate(['AA', 'C1', 'C2', 'C3']):
        for hid, hnam in enumerate(["7", "8", "9", "J", "Q", "K", "T", "A"]):
            if card[sid][hid] > .5:
                print(f"{hnam}{snam} ", end='')


def sviz(state):
    for pid, pnam in enumerate(['S', 'E', 'N', 'W']):
        hviz(state[pid], pnam+'   ')
        print()
    print("| ", end='')
    for pid, pnam in enumerate(['W', 'N', 'E']):
        print(f"{pnam}: ", end='')
        cviz(state[6-pid])
        print(" | ", end='')
    print()
    print()
    for tid, tnam in enumerate(['SN', 'EW'], 7):
        v = hviz(state[tid], tnam+'  ')
        print(v)


def print_params(params):
    print()
    for k, v in params.items():
        if k[0] != '_':
            if isinstance(v, int):
                v = ufmt(v)
            print(f"{k}: {v}")
    print()
