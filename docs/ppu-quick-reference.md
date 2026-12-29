# PPU Quick Reference

**tile**: Is a square of 8x8 pixels;
**scanline**: it's a row that has 1 pixel of height, and goes trough all the screen;


### decodedTile() legge i pixel

Il tile è salvato in 16 byte. Ogni coppia di byte descrive una riga di 8 pixel. Per ciascun pixel, decodeTilePixel() prende un bit dal primo byte e uno dal secondo. Insieme, quei due bit danno un Color ID da 0 a 3.

Con la coppia 0x55, 0x33 del tuo tile di prova ottieni la riga 0 1 2 3 0 1 2 3. decodedTile() ripete il procedimento per tutte e otto le righe. Alla fine puoi leggere il Color ID di un pixel con tile[y][x], dove y e x sono coordinate dentro il tile. Ppu.cpp

### drawBackgroundTile() scrive i pixel

Questa funzione riceve il tile già decodificato e la posizione del suo angolo in alto a sinistra, nel tuo caso (76, 68). Per ogni tile[y][x], usa backgroundShade() per convertire il Color ID in una tonalità secondo il valore corrente di BGP. Poi scrive quella tonalità nel framebuffer, alla riga 68 + y e alla colonna 76 + x. Ppu.cpp
