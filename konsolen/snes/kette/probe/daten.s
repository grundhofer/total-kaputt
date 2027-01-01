;;; Eingebundene Bilddaten (erzeugt von bilder.py)
              .rtmodel version, "1"
              .rtmodel core, "*"
              .public vorne, sprites, farben, himmel_rg, himmel_b, ton
              .section cfar, rodata
vorne:        .incbin "vorne.bin"
              .section cfar, rodata
sprites:      .incbin "sprites.bin"
              .section cfar, rodata
farben:       .incbin "farben.bin"
              .section cfar, rodata
himmel_rg:    .incbin "himmel_rg.bin"
              .section cfar, rodata
himmel_b:     .incbin "himmel_b.bin"
              .section cfar, rodata
ton:          .incbin "ton.bin"
