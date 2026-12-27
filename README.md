# Arduino Lab

**Navegação** · [Experimento disponível](#experimento-disponível) · [Boas práticas de segurança](#boas-práticas-de-segurança) · [Estrutura](#estrutura) · [Código e estudo](docs/ENGENHARIA_REVERSA.md)

Versão de fontes 0.1.0. Laboratório de experimentos de eletrônica, programação embarcada e automação com Arduino usando **C e C++**.

## Mapa da arquitetura

<!-- mapa-arquitetura: referencia-2026-12-17 -->

São três sketches independentes. Os testes em computador exercitam a lógica sem placa; o CI também compila para Arduino Uno, sem validar o circuito físico.

```mermaid
flowchart TD
  subgraph MAPA["Três experimentos independentes"]
    subgraph BLINK["LED integrado"]
      A("Pisca-pisca<br/>blink.ino")
      F("LED_BUILTIN")
      A -->|alterna| F
    end
    subgraph DEBOUNCE["Botão e simulação"]
      B("Leitura D2<br/>button-debounce.ino")
      G("Simulador de amostras, eventos e resumo<br/>debounce_sim.c")
      C("Filtro C11<br/>debounce.c")
      BF("LED integrado")
      B -->|filtra leitura| C
      G -->|reusa filtro| C
      C -->|estado estável| B
      B -->|acende| BF
    end
    subgraph SERIAL["Temporização"]
      D("Monitor serial (até 16 bytes por loop)<br/>serial-blink.ino")
      E("Regra de intervalo<br/>timing.h")
      DF("LED integrado")
      D -->|consulta| E
      D -->|alterna| DF
    end
    F ~~~ B
    BF ~~~ D
  end
  classDef card fill:#f1f3ff,stroke:#8b80ad,color:#222440
  classDef output fill:#e6f4ea,stroke:#82a993,color:#20362b
  class A,B,C,D,E,G card
  class F,BF,DF output
  style MAPA fill:#e4e8fb,stroke:#9b8cba,color:#232642
  style BLINK fill:#eef3ff,stroke:#8b80ad,color:#222440
  style DEBOUNCE fill:#e9f4ef,stroke:#8b80ad,color:#222440
  style SERIAL fill:#fcf0e6,stroke:#8b80ad,color:#222440
  linkStyle default stroke:#51466e,stroke-width:2px
```

O [simulador](tools/debounce_sim.c) e o [sketch do botão](experiments/button-debounce/button-debounce.ino) chamam o mesmo [módulo de debounce](experiments/button-debounce/debounce.c). O simulador imprime eventos no terminal e não aciona o LED. No pisca-pisca serial, a [função de temporização](experiments/serial-blink/timing.h) só decide se chegou a hora de alternar; quem aciona o LED é o [sketch](experiments/serial-blink/serial-blink.ino).

## Experimento disponível

### [Blink — LED integrado](experiments/blink/README.md)

O primeiro experimento usa apenas o LED integrado da placa (LED_BUILTIN), sem componentes ou ligações externas. Consulte as instruções antes de compilar e carregar o sketch.

### [Button debounce — botão com pull-up](experiments/button-debounce/README.md)

O segundo experimento lê um botão em D2 com INPUT_PULLUP. A lógica de debounce de 35 ms usa um módulo em **C11**, integrado ao sketch Arduino e testável em computador sem placa.


### [Serial Blink — LED sem bloqueio](experiments/serial-blink/README.md)

Terceiro experimento: temporização do LED integrado com `millis()`, comandos simples no monitor serial, leitura limitada a 16 bytes por passagem para conferir a temporização entre rajadas e teste portável de estouro do contador. O CI compila para Arduino Uno e executa o teste C++ nativo.

## Boas práticas de segurança

- Selecione o modelo exato da placa e verifique seus limites elétricos antes de ligar qualquer circuito.
- Não conecte componentes diretamente a uma alimentação sem conferir tensão, corrente e polaridade.
- Nunca conecte a rede elétrica residencial a uma placa Arduino.
- Documente placa, tensão, componentes, pinos e esquema em cada novo experimento.
- Teste o sketch em bancada e mantenha fios e circuitos desligados durante alterações de montagem.

## Estrutura

```text
experiments/
├── blink/             # LED integrado
├── button-debounce/   # botão, filtro C e instruções
└── serial-blink/      # temporizador sem bloqueio
tools/
└── debounce_sim.c     # simulador nativo de amostras
tests/                 # testes e exemplos de entrada/saída
docs/                  # engenharia reversa e validação
```

## Testes nativos em C

Sem placa conectada, rode:

```bash
gcc -std=c11 -Wall -Wextra -Werror -pedantic tests/debounce_test.c experiments/button-debounce/debounce.c -o debounce_test
./debounce_test
```

O teste verifica ruídos do botão, acionamento, soltura e o retorno de `millis()` ao zero. O GitHub Actions compila o módulo em C e o sketch para Arduino Uno.

### Simulador de botão em C

Você também pode simular o circuito sem uma placa física. Cada linha representa `milissegundos nivel`, onde `0` indica botão pressionado e `1` indica botão solto (`INPUT_PULLUP`):

```bash
gcc -std=c11 -Wall -Wextra -Werror -pedantic tools/debounce_sim.c experiments/button-debounce/debounce.c -o debounce_sim
./debounce_sim < tests/debounce_samples.txt
./debounce_sim --threshold-ms 50 < tests/debounce_slow_samples.txt
./debounce_sim --summary < tests/debounce_samples.txt
```

Com o padrão de **35 ms**, a saída esperada é `50 PRESSED` e `90 RELEASED`. Com **50 ms**, o segundo conjunto produz `65 PRESSED` e `120 RELEASED`. O simulador verifica os dados de entrada, rejeita tempos fora de ordem e permite ajustar o intervalo de debounce de **1 a 10.000 ms**. Os testes automáticos comparam a saída aos eventos esperados.

Para anotar um roteiro, inclua linhas vazias ou comentários com `#` no início
da linha (espaços antes de `#` são permitidos). Comentários na mesma linha
de uma amostra continuam inválidos. Linhas com byte NUL são rejeitadas mesmo se
o prefixo parecer válido. O simulador trabalha em fluxo: um erro posterior
retorna código 2, mas eventos já impressos permanecem; não use uma saída
parcial como relatório integral. O código 1 indica falha de leitura ou escrita detectada pelo programa. Os dois tokens devem ser separados por espaço em branco; a linha segue limitada pelo buffer de 256 bytes.

O modo opcional `--summary` imprime apenas `samples=9 pressed=1 released=1` para o primeiro roteiro: amostras válidas e transições estáveis, sem timestamps. Ignora comentários e linhas vazias, aceita a opção de limiar em qualquer ordem e rejeita opções repetidas. Só emite o resumo após validar todo o fluxo; uma amostra inválida resulta em código 2 sem relatório parcial. Um erro de escrita retorna 1.

Experimentos futuros devem ser adicionados em pastas independentes para manter instruções e circuitos isolados.

### Testes nativos C++ (sem placa)

```bash
g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/blink_sketch_test.cpp -o blink_sketch_test
./blink_sketch_test
g++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/serial_blink_test.cpp -o serial_blink_test
./serial_blink_test
```

Esses testes verificam comportamento dos sketches e temporização em ambiente
simulado. Eles não substituem o teste elétrico em uma placa. Consulte os guias
dos três experimentos para compilação com Arduino IDE/CLI e montagem.

## Pacote de fontes local

Em Linux, com GCC, G++ e Python 3, execute:

```bash
python3 tests/test_simulator.py
python3 tests/test_package.py
python3 tools/package_release.py arduino-lab-0.1.0.zip
```

O ZIP inclui apenas fontes, testes, exemplos, documentação e a licença MIT do
projeto. O teste compara duas construções, confere CRC e SHA256SUMS, extrai o
pacote, compila os três testes nativos e executa o simulador. A saída do
pacote não sobrescreve arquivos existentes. Para rollback, preserve o ZIP
da versão anterior e extraia-o em outra pasta.

Arduino CLI, compilador AVR e o core da placa são instalados separadamente;
o ZIP não distribui seus binários nem firmware que os incorpore. A licença
MIT do projeto não substitui as licenças desses componentes. A compilação
Uno na CI não valida circuito físico, alimentação ou comportamento na placa.
Não se afirma certificação elétrica ou produto de hardware comercial.

## Verificação antes de contribuir

O [guia de validação](docs/GUIA_DE_VALIDACAO.md) descreve o estado do código, as verificações reproduzíveis e os riscos a observar ao revisar novas alterações.

## Código e roteiro de estudo

Por que uma transição de botão precisa de estabilidade e como testá-la sem hardware? O [guia de engenharia reversa](docs/ENGENHARIA_REVERSA.md) reúne o mapa dos módulos e uma pergunta técnica baseada no projeto.

Mantido por [João Junior](https://github.com/juniordev830).
