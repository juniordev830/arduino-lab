# Histórico

## Não publicado

- Simulador nativo oferece resumo de amostras e transições estáveis sem timestamps, emitido somente após validar toda a entrada.

- Serial Blink limita a leitura serial por passagem do loop para manter a verificação periódica do temporizador durante rajadas; teste nativo cobre a fila restante e comandos em ordem.

## 0.1.0 — laboratório de fontes

- Simulador exige separação entre tokens inteiros completos e detecta falhas de escrita.
- Testes nativos e de pacote extraído, com três experimentos independentes.
- Pacote de fontes MIT reproduzível; não inclui firmware compilado ou ferramentas Arduino.
