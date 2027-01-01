/* Klangbank und Pakete der Anzeige teilen sich den Platz: Die Bank wird nur gebraucht, bis klang_start sie in den Tonspeicher geschoben hat. */
    .section .data.bank, "aw"
    .align 4
    .global ton_vb, paket
ton_vb:
paket:
    .incbin "ton.vb"
    .space 312000 - 293760
    .global paket_ende
paket_ende:
