              .rtmodel version, "1"
              .rtmodel core, "*"
              .public nmi_schnell, nmi_zahl, ton_daten
              .section znear, bss
nmi_zahl:     .space 2
              .section farcode, text
nmi_schnell:  rep     #0x30
              pha
              lda     long:nmi_zahl
              inc     a
              sta     long:nmi_zahl
              sep     #0x20
              lda     long:0x004210
              rep     #0x30
              pla
              rti
              .section chuge, rodata
ton_daten:    .incbin "ton.bin"
