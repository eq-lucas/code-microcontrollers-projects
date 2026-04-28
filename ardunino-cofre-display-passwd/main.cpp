
#include <avr/io.h>
#include <util/delay.h>
#include <avr/pgmspace.h>

#define tst_bit(Y,bit_x) (Y&(1<<bit_x))
#define clr_bit(Y,bit_x) (Y&=~(1<<bit_x))
#define set_bit(Y,bit_x) (Y|=(1<<bit_x))

#define LINHA PIND
#define COLUNA PORTD

#define TECLA_NENHUMA 0xFF
#define DISPLAY_APAGADO 0xFF

#define INTERVALO_DISPLAY 3
#define INTERVALO_DEBOUNCE 180

const unsigned char teclado[4][4] PROGMEM = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

const unsigned char Tabela[] PROGMEM = {
  0x40, 0x79, 0x24, 0x30,
  0x19, 0x12, 0x02, 0x78,
  0x80, 0x18, 0x08, 0x03,
  0x46, 0x21, 0x06, 0x0E
};

unsigned char display_valores[5] = {
  DISPLAY_APAGADO,
  DISPLAY_APAGADO,
  DISPLAY_APAGADO,
  DISPLAY_APAGADO,
  DISPLAY_APAGADO
};

unsigned char senha[5];
unsigned char entrada[5];

char qtd_digitados = 0;
char cofre_aberto = 1;
char display_atual = 0;

unsigned char ultima_tecla = TECLA_NENHUMA;

unsigned long tempo_display = 0;
unsigned long tempo_debounce = 0;

const unsigned char seletores[5] = {
  PB5, PB4, PB3, PB2, PB1
};

void write_disp(unsigned char val)
{
  PORTC = val;
  PORTB &= ~(1 << PB0);
  PORTB |= (0x01) & (val >> 6);
}

void apagar_segmentos()
{
  write_disp(0xFF);
}

void desligar_todos_displays()
{
  PORTB &= ~0b00111110;
}

void ligar_display(char pos)
{
  set_bit(PORTB, seletores[pos]);
}

void limpar_displays()
{
  for (char i = 0; i < 5; i++) {
    display_valores[i] = DISPLAY_APAGADO;
  }
}

void atualizar_display()
{
  unsigned char valor;
  unsigned char padrao;

  desligar_todos_displays();

  valor = display_valores[display_atual];

  if (valor == DISPLAY_APAGADO) {
    apagar_segmentos();
  } else {
    padrao = pgm_read_byte(&Tabela[valor]);
    write_disp(padrao);
    ligar_display(display_atual);
  }

  display_atual++;

  if (display_atual >= 5) {
    display_atual = 0;
  }
}

void atualizar_led_cofre()
{
  if (cofre_aberto) {
    set_bit(PORTD, PD3);
  } else {
    clr_bit(PORTD, PD3);
  }
}

unsigned char ler_teclado()
{
  unsigned char j;
  unsigned char linha;
  unsigned char tecla = TECLA_NENHUMA;

  for (char coluna = 0; coluna < 3; coluna++) {
    PORTD |= 0b00000111;

    clr_bit(COLUNA, coluna);

    _delay_us(50);

    linha = LINHA >> 4;

    for (j = 0; j < 4; j++) {
      if (!tst_bit(linha, j)) {
        tecla = pgm_read_byte(&teclado[j][coluna]);
      }
    }

    set_bit(COLUNA, coluna);
  }

  PORTD |= 0b00000111;

  atualizar_led_cofre();

  return tecla;
}

char eh_digito(unsigned char tecla)
{
  return (tecla >= '0' && tecla <= '9');
}

unsigned char obter_tecla_nova()
{
  unsigned char tecla_lida = ler_teclado();

  if (tecla_lida == TECLA_NENHUMA) {
    ultima_tecla = TECLA_NENHUMA;
    return TECLA_NENHUMA;
  }

  if (tecla_lida != ultima_tecla && (millis() - tempo_debounce) >= INTERVALO_DEBOUNCE) {
    ultima_tecla = tecla_lida;
    tempo_debounce = millis();
    return tecla_lida;
  }

  return TECLA_NENHUMA;
}

void adicionar_digito_display(unsigned char digito)
{
  display_valores[0] = display_valores[1];
  display_valores[1] = display_valores[2];
  display_valores[2] = display_valores[3];
  display_valores[3] = display_valores[4];
  display_valores[4] = digito;
}

void salvar_entrada_como_senha()
{
  for (char i = 0; i < 5; i++) {
    senha[i] = entrada[i];
  }
}

char senha_correta()
{
  for (char i = 0; i < 5; i++) {
    if (entrada[i] != senha[i]) {
      return 0;
    }
  }

  return 1;
}

void processar_5_digitos()
{
  if (cofre_aberto) {
    salvar_entrada_como_senha();
    cofre_aberto = 0;
  } else {
    if (senha_correta()) {
      cofre_aberto = 1;
    }
  }

  atualizar_led_cofre();

  limpar_displays();

  qtd_digitados = 0;
}

void processar_tecla(unsigned char tecla)
{
  unsigned char digito;

  if (!eh_digito(tecla)) {
    return;
  }

  digito = tecla - '0';

  entrada[qtd_digitados] = digito;

  qtd_digitados++;

  adicionar_digito_display(digito);

  if (qtd_digitados >= 5) {
    processar_5_digitos();
  }
}

void setup()
{
  DDRB = 0xFF;
  DDRD = 0x0F;
  PORTD = 0xFF;
  UCSR0B = 0x00;

  DDRC = 0xFF;
  PORTC = 0xFF;

  PORTB |= 0x01;
  PORTB |= 0b00111111;

  limpar_displays();

  apagar_segmentos();

  desligar_todos_displays();

  cofre_aberto = 1;

  atualizar_led_cofre();

  tempo_display = millis();
  tempo_debounce = millis();
}

void loop()
{
  unsigned char nr;

  if ((millis() - tempo_display) >= INTERVALO_DISPLAY) {
    tempo_display = millis();
    atualizar_display();
  }

  nr = obter_tecla_nova();

  if (nr != TECLA_NENHUMA) {
    processar_tecla(nr);
  }
}

