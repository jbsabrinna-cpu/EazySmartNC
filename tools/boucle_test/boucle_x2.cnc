; Test EazyNC 2b : boucle qui suit une cible X machine (#29001) à la vitesse #29006.
; Nouvelle cible quand #29004 change. Fin quand #29003 <> 0 (ou Cycle Cancel).
IF #50001
#29002 = -1
#29005 = #29004
N10
IF #50001
IF #29003 != 0 THEN GOTO 90
IF #29004 == #29005 THEN GOTO 20
#29005 = #29004
G53 X[#29001] L[#29006]
N20
G4 P0.01
GOTO 10
N90
#29002 = -2
