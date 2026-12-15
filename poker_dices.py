from cmd import PROMPT
from operator import index
from random import randint
# 0, 1, 2, 3, 4 and 5 corresponding to Ace, King, Queen,
# Jack, 10 and 9 respectively

HAND= ['Ace', 'King', 'Queen', 'Jack', '10', '9']
PROMPT= ['Which dice do you want to keep for the second roll?', 'Which dice do you want to keep for the third roll?']
def roll_dice():
    return [randint(0, 5) for _ in range(5)]

def display(hand):
    return ' '.join(HAND[v] for v in hand)

def play():
    hand=[]
    hand=roll_dice()
    print('The roll is:', display(hand))
    print('It is a', classify(hand))
    print(PROMPT[0])
    indexs = []
    keep_dice = input().split()
    if keep_dice == ['all']:
        print('Ok, done.')
    elif all(i in HAND for i in keep_dice):
        pass  # TODO: implement keep logic

    for index, i in enumerate(hand):
        if str(i) in keep_dice:
            indexs.append(index)
    
    
