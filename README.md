# Laboratório de eletrônica

Estudos e projetos de eletrônica com ESP32.

## O que tem aqui

| Pasta | Conteúdo |
|---|---|
| [`projetos/`](projetos) | Códigos para o ESP32, um projeto por pasta |
| [`guia-fundamentos/`](guia-fundamentos) | Guia interativo: tensão, corrente, resistores, componentes, pinos e PWM |
| [`protoboard/`](protoboard) | Editor de protoboard que aponta erros de ligação, como LED sem resistor e curto-circuito |

O guia e o editor são páginas web. Baixe o repositório e abra o `index.html` de cada pasta no navegador.

## Projetos

### wifi-led-control

Sete LEDs com quatro efeitos de luz, acionados por uma página web ou por um interruptor.

**Peças**

- ESP32 DevKit V1 (30 pinos)
- 7 LEDs
- 7 resistores de 220 Ω, um para cada LED
- 1 interruptor
- Protoboard e jumpers

**Ligações**

| Pino do ESP32 | Vai para |
|---|---|
| 16 (RX2), 17 (TX2), 18, 19, 21, 22, 23 | resistor → perna longa do LED; perna curta → GND |
| 4 | um terminal da ponta do interruptor |
| GND | terminal do meio do interruptor |

O interruptor usa o resistor interno do ESP32 (`INPUT_PULLUP`), então não precisa de outro.

**Como rodar**

1. Instale a [Arduino IDE](https://www.arduino.cc/en/software) e, no gerenciador de placas, o pacote **esp32** da Espressif (uso a versão 3.3.12).
2. Na pasta do projeto, copie o arquivo de exemplo e preencha com a sua rede de 2,4 GHz:

   ```bash
   cp segredos.exemplo.h segredos.h
   ```

3. Abra `wifi-led-control.ino`, escolha a placa **DOIT ESP32 DEVKIT V1** e envie.
4. No monitor serial, em 115200, veja o endereço IP. Com o celular ou o computador na mesma rede, abra esse IP ou <http://testes.local>.

**Efeitos**

| Endereço | Efeito |
|---|---|
| `/db` | Dois LEDs andam juntos, ida e volta |
| `/fo` | Os LEDs acendem em sequência e apagam, com um a menos por vez |
| `/sl` | Acendem um a um e apagam na ordem inversa |
| `/il` | Um LED por vez, ida e volta |

Com o interruptor ligado, os quatro efeitos se repetem sem parar.

**Limitação conhecida:** a página só responde quando o efeito atual termina, porque o código usa `delay`.

## Cuidados

- Os pinos do ESP32 aceitam no máximo 3,3 V.
- Todo LED precisa do seu próprio resistor.
- Desligue o USB antes de mexer nos fios.
- A página não tem senha. Use só na rede de casa e não a exponha na internet.
- O `segredos.h` guarda a senha do Wi-Fi e fica fora do Git. Nunca coloque a senha no `segredos.exemplo.h`.
