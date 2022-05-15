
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
