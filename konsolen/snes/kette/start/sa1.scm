;;; Speicherplan fuer Module mit SA-1.
;;; Bank0 $8000-$FFFF -> Datei $0000 (dieselben Bytes wie $C0:0000-$7FFF),
;;; $C0:8000 -> Datei $8000, ab $C1 fortlaufend.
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
                (address (#xc08000 . #xc0ffff))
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
