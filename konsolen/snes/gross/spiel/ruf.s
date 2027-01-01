;;; Aufrufe aus dem Spiel (Datenbank $40) in den Kern (Datenbank $41). A, X und _Dp bleiben unberuehrt.
              .rtmodel version, "1"
              .rtmodel core, "*"
ruf           .macro  aussen, innen
              .public \aussen
              .extern \innen
\aussen:      phb
              pea     #0x4141
              plb
              plb
              jsl     long:\innen
              plb
              rtl
              .endm
              .section farcode, text
              ruf     k_laden, b_laden
              ruf     k_takt, b_takt
              ruf     k_treffer, b_treffer
              ruf     k_sprengung, b_sprengung
              ruf     k_auflast, b_auflast
              ruf     k_lastbild, b_lastbild
              ruf     k_lastbild_aus, b_lastbild_aus
              ruf     k_sichern, b_sichern
              ruf     k_zurueck, b_zurueck
              ruf     k_ordnen, b_ordnen
              ruf     k_setzen, b_setzen
              ruf     k_entfernen, b_entfernen
              ruf     k_seil, b_seil
