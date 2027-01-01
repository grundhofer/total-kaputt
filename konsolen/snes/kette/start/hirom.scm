;;; Speicherplan: HiROM + FastROM.
;;; Kein "scatter-to": damit bricht ln65816 5.19 intern ab. Statt dessen legt
;;; rom_fertig.py jedes Stueck an die richtige Stelle der ROM-Datei:
;;;   Bank0 $8000-$FFFF  -> Datei $8000 (dieselben Bytes wie $C0:8000)
;;;   $C0:0000-$7FFF     -> Datei $0000,   ab $C1 fortlaufend
;;; Mehr ROM: Ende von FastROM anheben (bis #xffffff = 4 MB) und in kopf.s die
;;; Groesse sowie in bauen.sh ROM_KB anpassen.
(define memories
        '((memory DirectPage
                (address (#x0 . #xff))
                (type RAM)
                (section registers ztiny tiny))
        (memory LoRAM
                (address (#x100 . #x1fff))
                (type RAM)
                (qualifier near)
                (section (stack (#x100 . #x3ff)) data zdata znear near))
        (memory WRAM7E
                (address (#x7e2000 . #x7effff))
                (type RAM)
                (qualifier far)
                (section zfar far))
        (memory WRAM7F
                (address (#x7f0000 . #x7fffff))
                (type RAM)
                (qualifier far)
                (section bild7f zfar far))
        (memory Bank0
                (address (#x8000 . #xffaf))
                (type ROM)
                (qualifier near)
                (section code compactcode cdata cnear switch itiny idata inear data_init_table))
        (memory KopfErweitert
                (address (#xffb0 . #xffbf))
                (type ROM)
                (qualifier near)
                (section snesheaderextended))
        (memory Kopf
                (address (#xffc0 . #xffdf))
                (type ROM)
                (qualifier near)
                (section snesheader))
        (memory Vektoren
                (address (#xffe0 . #xffff))
                (type ROM)
                (qualifier near)
                (section (vektoren #xffe0)))
        (memory FastROMc0
                (address (#xc00000 . #xc07fff))
                (type ROM)
                (qualifier far)
                (section farcode cfar ifar))
        (memory FastROM
                (address (#xc10000 . #xc7ffff))
                (type ROM)
                (qualifier far)
                (section farcode cfar chuge ifar ihuge))

        (block stack (size #x300))
        (block heap (size 0))
        (base-address _DirectPageStart DirectPage 0)
        (base-address _NearBaseAddress LoRAM 0)
    ))
