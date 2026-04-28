int minutos = 0;
int segundos = 0;
int estado = 0;

long tempo_multiplex = 0;
long tempo_relogio = 0;
long tempo_buzzer = 0;
int digito_atual = 0;

long tempo_clk = 0;
long tempo_sw = 0;
char laststate_clk;
char laststate_sw;

const char digitos[10] = {
    0b11000000,
    0b11111001,
    0b10100100,
    0b10110000,
    0b10011001,
    0b10010010,
    0b10000010,
    0b11111000,
    0b10000000,
    0b10010000
};

void setup() {
    DDRC |= 0b00111111;
    
    DDRD |= (1 << DDD7) | 0b00001111; 

    DDRB |= (1 << DDB3) | (1 << DDB4);

    DDRB &= ~((1 << DDB0) | (1 << DDB1) | (1 << DDB2)); 
    
    PORTB |= (1 << PORTB0) | (1 << PORTB1) | (1 << PORTB2); 

    laststate_clk = PINB & (1 << PINB0);
    laststate_sw = PINB & (1 << PINB2);
}

void loop() {
    if (millis() - tempo_multiplex >= 5) {
        tempo_multiplex = millis();

        int valores_display[4];
        valores_display[0] = minutos / 10;  
        valores_display[1] = minutos % 10;  
        valores_display[2] = segundos / 10; 
        valores_display[3] = segundos % 10; 

        PORTD &= ~0b00001111;    
        PORTB |= (1 << PORTB3);  

        char padrao = digitos[valores_display[digito_atual]];

        PORTC = (PORTC & 0b11000000) | (padrao & 0b00111111);
        char bit_g = (padrao >> 6) & 0x01;
        if (bit_g == 1) {
            PORTD |= (1 << PORTD7);  
        } else {
            PORTD &= ~(1 << PORTD7); 
        }

        if (digito_atual == 1) { 
            if (estado == 1) { 
                if ((millis() % 1000) > 500) {
                    PORTB &= ~(1 << PORTB3); 
                }
            } else { 
                PORTB &= ~(1 << PORTB3); 
            }
        }

        PORTD |= (1 << (3 - digito_atual)); 

        digito_atual++;
        if (digito_atual > 3) digito_atual = 0;
    }

    if (estado == 0) {
        char leitura_clk = PINB & (1 << PINB0); 

        if (leitura_clk != laststate_clk && (millis() - tempo_clk) > 5) {
            tempo_clk = millis();

            if (leitura_clk == 0) { 
                char leitura_dt = PINB & (1 << PINB1); 
                if (leitura_dt == 0) {
                    segundos++;
                    if (segundos > 59) {
                        segundos = 0;
                        minutos++;
                        if (minutos > 99) minutos = 99; 
                    }
                } else {
                    segundos--;
                    if (segundos < 0) {
                        if (minutos > 0) {
                            segundos = 59;
                            minutos--;
                        } else {
                            segundos = 0; 
                        }
                    }
                }
            }
            laststate_clk = leitura_clk;
        }

        char leitura_sw = PINB & (1 << PINB2); 
        if (leitura_sw != laststate_sw && (millis() - tempo_sw) > 10) {
            tempo_sw = millis();
            if (leitura_sw == 0) {
                if (minutos > 0 || segundos > 0) {
                    estado = 1; 
                    tempo_relogio = millis(); 
                }
            }
            laststate_sw = leitura_sw;
        }
    } 
    
    else if (estado == 1) {
        if (millis() - tempo_relogio >= 1000) {
            tempo_relogio += 1000; 
            
            segundos--; 
            if (segundos < 0) {
                segundos = 59;
                minutos--;
            }

            if (minutos == 0 && segundos == 0) {
                estado = 2; 
                tempo_buzzer = millis(); 
            }
        }

        char leitura_sw = PINB & (1 << PINB2); 
        if (leitura_sw != laststate_sw && (millis() - tempo_sw) > 10) {
            tempo_sw = millis();
            if (leitura_sw == 0) { 
                estado = 0; 
            }
            laststate_sw = leitura_sw;
        }
    } 
    
    else if (estado == 2) {
        PORTB |= (1 << PORTB4); 

        if (millis() - tempo_buzzer >= 300) {
            PORTB &= ~(1 << PORTB4); 
            estado = 0; 
        }
    }
}
