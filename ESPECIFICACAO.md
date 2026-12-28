# Especificação do S@rpente para Wii

Cópia da especificação de 26/12/2026, com a seção de som (efeitos e música) acrescentada em 27/12/2026. Original: https://claude.ai/artifact/R5EbhvpATwF38q4xfmeJkG

## Visão geral

S@rpente é um jogo da cobrinha e a prova de conceito do [jogo do motoboy](https://claude.ai/artifact/4tRWauudHC6VpVi3UKwwk7), o S@rnentos. Ele confirma que compilação, vídeo, controle e revezamento funcionam antes do projeto maior.

O jogador guia a cobra em um campo fechado, come para crescer e evita bater nas paredes e em si mesma. Jogam de 1 a 4 pessoas, uma por vez, com ranking no final.

**Fora desta versão:** recorde salvo no SD, obstáculos, fases e comida especial.

Os números são valores iniciais, para ajustar jogando.

O nome junta Saraiva e serpente. Na tela aparece sempre como S@rpente; em pastas e arquivos, como `sarpente`, sem o @.

## Regras do jogo

- **Campo:** grade de 20 x 20 blocos, cercada por paredes.
- **Cobra:** começa com 3 blocos, no centro, andando para a direita.
- **Direção:** muda no próximo bloco. Comando para o sentido oposto é ignorado, para a cobra não bater em si mesma sem querer.
- **Comandos rápidos:** até 2 direções ficam na fila, para curvas em sequência não se perderem.
- **Comida:** uma por vez, em um bloco livre sorteado. Vale 10 pontos e aumenta a cobra em 1 bloco.
- **Velocidade:** começa em 6 blocos por segundo e sobe 0,5 a cada 5 comidas, até o limite de 12.
- **Colisão:** bater na parede ou no próprio corpo custa uma vida.
- **Vidas:** 3 por jogador. A cada vida perdida, a cobra volta ao tamanho e à velocidade iniciais, mas os pontos ficam.
- **Campo cheio:** se a cobra ocupar todos os blocos, o jogador ganha 1.000 pontos e encerra sua participação.

## Multiplayer

Na tela de título, escolhe-se 1, 2, 3 ou 4 jogadores. A partir de 2, a vez passa a cada vida perdida, como no jogo do motoboy.

- **Troca:** entra o próximo jogador que ainda tem vidas, na ordem 1, 2, 3, 4.
- **Separado por jogador:** vidas, pontos e maior tamanho alcançado.
- **Quem perde a última vida:** sai da partida, e os outros continuam.
- **Último restante:** joga suas vidas seguidas até acabarem.
- **Identificação:** cada jogador tem uma cor de cobra: verde, azul, amarela ou vermelha.
- **Controles:** cada um usa o seu Wiimote, ou todos passam o mesmo de mão em mão.

### Ranking final

Quando todos ficam sem vidas ou encerram a participação, aparece a classificação, da maior para a menor pontuação.

- Cada linha mostra posição, jogador com sua cor, pontos e maior tamanho da cobra.
- Empate em pontos: vence quem teve a maior cobra. Se continuar empatado, dividem a posição.
- Com 1 jogador, a tela mostra só o resultado dele.

## Telas e controles

A tela tem 640 x 480 pixels: 480 x 480 para o campo, com blocos de 24 x 24, e 160 x 480 para o painel. O painel mostra o jogador da vez, vidas, pontos e tamanho da cobra, além dos pontos dos outros jogadores.

| Tela | O que mostra | Para onde vai |
| --- | --- | --- |
| Título | S@rpente e escolha de 1 a 4 jogadores | Jogo ou troca de jogador |
| Troca de jogador | Quem joga agora, com cor, vidas e pontos; espera o botão 2 | Jogo |
| Jogo | Campo e painel | Pausa, nova vida, troca de jogador ou ranking final |
| Pausa | Continuar ou sair | Jogo ou título |
| Ranking final | Classificação dos participantes | Nova partida ou título |

**Controles, com o Wiimote deitado:**

| Botão | Ação |
| --- | --- |
| Direcional | Guiar a cobra e navegar nos menus |
| 2 | Confirmar |
| 1 | Voltar nos menus |
| + | Pausar |
| HOME | Sair do jogo |

## Som

O jogo tem efeitos sonoros curtos, gerados no próprio código, sem arquivos de áudio. Durante o jogo toca uma musiquinha em loop, que acelera junto com a cobra: 120 batidas por minuto a 6 blocos por segundo, até 240 a 12. A música para na pausa e na batida e recomeça a cada nova vida. Os volumes dos efeitos e da música são números ajustáveis, como os outros.

| Momento | Efeito |
| --- | --- |
| Comer | bipe curto subindo |
| Bater e perder uma vida | zumbido grave descendo |
| Campo cheio | quatro notas subindo |
| Troca de jogador | duas notas de chamada |
| Fim de jogo ou ranking final | três notas descendo |
| Mover nos menus | tique curto |
| Confirmar nos menus | bipe médio |
| Pausar e continuar | duas notas curtas |

## Técnica

O código é em C, com devkitPPC e libogc, compilado na VPS pela imagem Docker `devkitpro/devkitppc` e testado no Dolphin, no PC.

- **Biblioteca gráfica:** GRRLIB ou SDL. Fica a que compilar sem complicação na imagem, e a escolha vale também para o jogo do motoboy.
- **Desempenho:** 60 quadros por segundo, com o movimento da cobra controlado por tempo.
- **Lógica separada:** regras da cobra em arquivos sem nada específico do Wii, para testar também fora do console.

**O que o jogo do motoboy reaproveita:** Makefile e comando de compilação, inicialização de vídeo, leitura dos Wiimotes, texto na tela, painel lateral, estado por jogador, troca de jogador e ranking.

## Critérios de aceite

A prova de conceito está pronta quando todos os itens abaixo passarem.

- [ ] O projeto compila na VPS com um único comando e gera o `.dol`.
- [ ] O `.dol` abre no Dolphin e responde ao Wiimote simulado.
- [ ] Uma partida de 1 jogador vai do título ao resultado final.
- [ ] Partidas de 2, 3 e 4 jogadores passam a vez na ordem certa e pulam quem já saiu.
- [ ] Pontos e vidas de um jogador nunca aparecem no outro.
- [ ] O ranking sai na ordem certa, inclusive com empate.
- [ ] A comida nunca aparece em cima da cobra.
- [ ] Dá para jogar outra partida sem reiniciar o programa.
- [ ] Cada momento da tabela de som toca o seu efeito, no Dolphin e no console.
- [ ] A música toca durante o jogo e acelera junto com a cobra.
