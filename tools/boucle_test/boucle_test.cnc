; Test EazyNC : boucle SANS MOUVEMENT. Recopie #29001 dans #29002 en boucle.
; Fin quand #29003 <> 0 (ou Cycle Cancel).
IF #50001
#29002 = -1
N10
IF #50001
#29002 = #29001
G4 P0.05
IF #29003 == 0 THEN GOTO 10
#29002 = -2
