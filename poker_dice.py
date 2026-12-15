from random import randint, seed

# 0, 1, 2, 3, 4 and 5 corresponding to Ace, King, Queen,
# Jack, 10 and 9 respectively

NAMES = ['Ace', 'King', 'Queen', 'Jack', '10', '9']
_VALID = {
    'Ace': 0, 'King': 1, 'Queen': 2, 'Jack': 3, '10': 4, '9': 5,
    'A': 0, 'K': 1, 'Q': 2, 'J': 3,
}
# Display names used in play()
HAND_NAMES = [
    'Bust', 'One pair', 'Two pair', 'Three of a kind',
    'Full house', 'Straight', 'Four of a kind', 'Five of a kind'
]
# Names used in simulate() output
_SIM_NAMES = [
    'High card', 'One pair', 'Two pair', 'Three of a kind',
    'Full house', 'Straight', 'Four of a kind', 'Five of a kind'
]


# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

def roll_dice(n=5):
    return [randint(0, 5) for _ in range(n)]


def _counts(hand):
    c = [0] * 6
    for v in hand:
        c[v] += 1
    return c


def _consecutive(vals):
    s = sorted(vals)
    return all(s[i + 1] - s[i] == 1 for i in range(len(s) - 1))


def classify(hand):
    """Return (rank 0-7, tiebreaker_value)."""
    c = _counts(hand)
    pairs = [v for v in range(6) if c[v] == 2]
    trips = [v for v in range(6) if c[v] == 3]
    quads = [v for v in range(6) if c[v] == 4]
    fives = [v for v in range(6) if c[v] == 5]

    if fives:
        return 7, fives[0]
    if _consecutive(hand):
        return 5, min(hand)
    if quads:
        return 6, quads[0]
    if trips and pairs:
        return 4, trips[0]
    if trips:
        return 3, trips[0]
    if len(pairs) == 2:
        return 2, max(pairs)
    if len(pairs) == 1:
        return 1, pairs[0]
    return 0, max(hand)


def display(hand):
    return ' '.join(NAMES[v] for v in sorted(hand))


# ---------------------------------------------------------------------------
# Interactive play helpers
# ---------------------------------------------------------------------------

def _keep_dice(hand):
    """Prompt until valid input; return list of indices to keep.

    Returns all 5 indices when the user types 'all'/'All'.
    Returns an empty list when the user presses Enter.
    Rejects the entire input if any token is invalid or unmatchable.
    """
    while True:
        raw = input().strip()

        # Empty input → reroll everything
        if not raw:
            return []

        # Keep all dice
        if raw.lower() == 'all':
            return list(range(5))

        parts = raw.split()

        # Step 1: validate every token is a recognised die name
        values = []
        for p in parts:
            v = _VALID.get(p)
            if v is None:
                values = None
                break
            values.append(v)

        if values is None:
            print('That is not possible, try again!')
            continue

        # Step 2: match each requested die to a unique position in the hand
        keep, used = [], set()
        for v in values:
            for i in range(5):
                if i not in used and hand[i] == v:
                    keep.append(i)
                    used.add(i)
                    break
            else:
                keep = None
                break

        if keep is None:
            print('That is not possible, try again!')
            continue

        return sorted(keep)


def _reroll(hand, keep):
    new = hand[:]
    for i in range(5):
        if i not in keep:
            new[i] = randint(0, 5)
    return new


# ---------------------------------------------------------------------------
# Public API
# ---------------------------------------------------------------------------

def play():
    """Play one interactive game of poker dice (up to 3 rolls)."""
    hand = roll_dice()
    print(f'The roll is: {display(hand)}')
    rank, _ = classify(hand)
    print(f'It is a {HAND_NAMES[rank]}')

    prompts = {1: 'Which dice do you want to keep for the second roll? ',
               2: 'Which dice do you want to keep for the third roll? '}

    for attempt in range(1, 3):
        print(prompts[attempt], end='')
        keep = _keep_dice(hand)

        if len(keep) == 5:
            print('Ok, done.')
            break

        hand = _reroll(hand, keep)
        print(f'The roll is: {display(hand)}')
        rank, _ = classify(hand)
        print(f'It is a {HAND_NAMES[rank]}')


def simulate(n=100000):
    """Roll 5 dice *n* times and report hand-type probabilities."""
    results = [0] * 8
    for _ in range(n):
        hand = roll_dice()
        results[classify(hand)[0]] += 1

    # Print order: Five > Four > Full house > Straight > Three > Two > One
    _ORDER = [7, 6, 4, 5, 3, 2, 1]
    for r in _ORDER:
        name = _SIM_NAMES[r]
        pct = results[r] / n * 100
        pad = ' ' if len(name) < 15 else ''
        print(f'{name:>15}{pad}: {pct:.2f}%')
