GRAPE = %000000001
APPLE = $0002
BANANA = $0003

TEST:



    LDA #$00
    LDA $01
    LDA %000000010,X
    LDA 3,Y
    LDA 400

    LDA 501,X
    LDA 600,y

    LDA ($0007)

    LDA (%00001000,X)
    LDA                    