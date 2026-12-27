"""Monophonic arrangements. 1..7=C4..B4, letters a..g=C5..B5,
A..G=C3..B3. Underscore extends one unit, # raises one semitone."""


def melody(unit, text):
    notes = []
    for token in ''.join(text.split()):
        if token == '_':
            notes[-1][1] += unit
        elif token == '#':
            notes[-1][0] += 1
        else:
            n = 'ABCDEFG1234567abcdefg'.index(token)
            notes.append([1 + (n//7)*12 + (0,2,4,5,7,9,11)[n%7], unit])
    assert all(0<n<=36 and 5<=d<=240 for n,d in notes)
    return notes

star = '1_1_5_5_6_6_5___ 4_4_3_3_2_2_1___'
bridge = '5_5_4_4_3_3_2___'

# Mozart K.331, III. Opening and octave refrain reduced to a single voice.
# Public domain edition: https://www.mutopiaproject.org/ftp/MozartWA/KV331/KV331_3_RondoAllaTurca/
turkish_a = 'GFE#F 1___21G1 3___434#3 765#6765#6 a___6_a_ 7_6_5_6_ 7_6_5_6_ 7_6_5_4#_ 3___'
turkish_c = '6_7_ a#___6_7_ a#_7_6_5#_ 4#_5#_6_7_ 5#_3_6_7_ a#___6_7_ a#_7_6_5#_ 4#_7_5#_3_ 6___'

songs = [melody(22, (star + bridge*2 + star)*2), melody(15, turkish_a*2 + turkish_c*2)]
