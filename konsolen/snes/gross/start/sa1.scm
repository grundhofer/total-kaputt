;;; Speicherplan des Spiels (SA-1, 2 MB). LoRAM endet bei $1AE0, dahinter liegt auf der Seite des Kerns die Sicherung. wcode laeuft im WRAM, liegt im ROM in Bank $CC.
;;; Ab $C3 legt rom_bau.py die Daten fest ab.
;;; Bank0 $8000-$FFFF -> Datei $0000 (dieselben Bytes wie $C0:0000-$7FFF),
;;; $C0:8000 -> Datei $8000, ab $C1 fortlaufend.
(define memories
        '((memory DirectPage
                (address (#x0 . #xbf))
                (type RAM)
                (section registers ztiny tiny))
        (memory LoRAM
                (address (#x100 . #x1adf))
                (type RAM)
                (qualifier near)
                (section (stack (#x100 . #x3ff)) data zdata znear near))
        (memory WRAM7E
                (address (#x7e2000 . #x7e7fff))
                (type RAM)
                (qualifier far)
                (section zfar far))
        (memory WCode
                (address (#x7e8000 . #x7effff))
                (type ROM)
                (qualifier far)
                (section wcode))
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
                (address (#xc08000 . #xc0ffff))
                (type ROM)
                (qualifier far)
                (section farcode cfar ifar))
        (memory FastROM
                (address (#xc10000 . #xc2ffff))
                (type ROM)
                (qualifier far)
                (section farcode cfar chuge ifar ihuge))

        (block stack (size #x300))
        (block heap (size 0))
        (base-address _DirectPageStart DirectPage 0)
        (base-address _NearBaseAddress LoRAM 0)
    ))
