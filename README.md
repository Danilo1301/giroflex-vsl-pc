# Giroflex VSL (Vehicle Siren Lights)

[English version](README_EN.md)

Giroflex e sirenes personalizáveis para as viaturas do GTA San Andreas, com editor dentro do jogo.

<img width="800" height="534" alt="f5229d91-1636-4d1f-b811-d6b7c120d11a" src="https://github.com/user-attachments/assets/2899006a-0026-4ad6-a95c-e6f79cfb51ab" />

## Créditos

- @Danilo1301 (autor original)
- @SAPMMODS (versão atualizada v3)

## Mods necessários

| Item | Para quê |
|---|---|
| GTA SA **1.0 US** | Versão do jogo suportada |
| ASI Loader | Carregar o `.asi` |
| Modloader | Carregar a pasta do mod |
| Open Limit Adjuster **ou** Fastman92 Limit Adjuster | O jogo original desenha poucas coronas |

Opcionais:

| Item | Para quê |
|---|---|
| [`bass.dll`](https://www.un4seen.com) | Sirenes, buzinas e rádio do mod |
| CLEO | Só para quem usa SilentPatch (veja [Problemas](#problemas)) |

## Como instalar

1. Baixe o `.zip` em [Releases](https://github.com/Danilo1301/giroflex-vsl-pc/releases).
2. Copie a pasta `GiroflexVSL` para dentro da pasta `modloader` do jogo.
3. Para ter som, coloque a `bass.dll` na pasta do GTA SA, junto do `gta_sa.exe` (também funciona ao lado do `GiroflexVSL.asi`). Quem usa SA-MP normalmente já tem.
4. Abra o jogo, entre em uma viatura e aperte **Ctrl + L**.

O pacote traz configurações e modelos para a viatura 596 e a moto 523, além de patterns e sirenes.

## Como usar

| Tecla | Função |
|---|---|
| Ctrl + L | Abrir/fechar o menu (Esc também fecha) |
| Ctrl + K | Controlador na tela |
| Ctrl + J | Ligar/desligar o giroflex |
| Ctrl + H | Trocar o tom da sirene |
| Ctrl + Z | Painel do grupo de luzes (padrão) |
| + / - | Próximo pattern / voltar |
| Ctrl + R | Recarregar os arquivos |

No menu:

- Segure o **botão direito** fora das janelas para girar a câmera.
- Arraste um marcador para mover o ponto no veículo (**Shift** muda a altura).
- **Ctrl + clique** em um controle deslizante para digitar o valor.
- O menu salva ao ser fechado. Também há o botão **Salvar**.

Teclas de sirene, buzina e pattern 1/2 vêm sem atribuição: configure em **Opções > Controlador**.

## Recursos

### Criar o giroflex de uma viatura
1. Na aba **Viatura**, clique em **+ Adicionar grupo** (ou **Duplicar** um pronto).
2. Na aba **Grupo > Ajustes**, escolha o número de luzes, a posição, a distância, a curva e as cores.
3. Escolha os patterns e, se quiser, a ordem e a duração de cada um.

### Criar patterns
Use o site [giroflex-pattern-editor](https://danilo1301.github.io/giroflex-pattern-editor/) e coloque o `.json` do pattern em `data/patterns`. Depois aperte **Ctrl + R** no jogo.

### Grupos e pontos
- **Direção visível:** Ambos, Frente, Trás ou Lados.
- **Acompanhar dummy:** a luz anda e gira junto com uma peça do modelo (ex.: guidão).
- **Posições livres:** cada ponto fica onde você colocar.
- **Grupo de posição:** esquerda, meio e direita.
- Na aba **Pontos**, cada ponto pode ter cor, direção e visibilidade próprias.

### Efeitos
- **Corona e flare:** tamanho, textura e brilho.
- **Ponto branco:** o miolo branco da luz.
- **Sombra no chão:** própria, por textura ou girando.
- **Luz e reflexo:** luz dinâmica simples ou reflexo realista, e iluminar a própria viatura.

### LEDs 3D
Peças do modelo chamadas `lightbar-led-1`, `lightbar-led-2`... ou `led-1`, `led-2`... acendem junto com as luzes. Dá para mudar o prefixo, o número inicial e as cores.

### Rotators
Escolha um ponto e a peça do modelo que gira. Há modo contínuo e vai e volta, com velocidade, eixo e direção da luz.

### Sirenes e sons
- Cada subpasta de `data/audios/vehicles` é um conjunto: `siren1`, `siren2`..., `horn`, `horn2` (`.wav`, `.mp3` ou `.ogg`).
- O `vehicles.ini` da subpasta lista os IDs que usam esses sons. O padrão fica em `data/audios/vehicles/config.ini`.
- Rádio policial: coloque os arquivos em `data/audios/radio`.
- Na aba **Som**: volumes, distância, eco e redução em primeira pessoa.
- Com a sirene ligada, a tecla de buzina do jogo toca a buzina da viatura.

### Controlador na tela
Painel de botões ou controle de mão: sirene, buzinas, tons, **Abordagem**, **Comboio** (sincroniza os patterns), emergência e botões AUX.

### Outras opções
Em **Opções**: idioma, cor e tamanho do menu, menu no formato mobile, NPCs com giroflex e dando passagem, remoção das luzes originais e ajustes de desempenho.

## Arquivos

Tudo fica em `modloader/GiroflexVSL/data`:

| Caminho | Conteúdo |
|---|---|
| `settings.ini` | Opções e teclas |
| `vehicles/` | Viaturas: `<id>.json` |
| `patterns/` | Padrões de piscar |
| `localization/` | Textos do menu (`pt-br.json`, `en.json`) |
| `textures/` | Coronas e sombras |
| `backup/` | Cópias feitas antes de sobrescrever |

**Pacotes de outras pessoas:** podem ficar em qualquer pasta da `modloader`. Uma pasta de viaturas precisa de um arquivo `.vsl-vehicle-config`; uma de patterns, `.vsl-patterns-config`.

## Problemas

- **Luzes tortas ou giradas:** causado pelo SilentPatch. Instale o CLEO: o script `Disable_SilentPatch_Corona_Rotation.cs` já vem na pasta `CLEO` do mod.
- **Sem som:** confira se a `bass.dll` está na pasta do GTA SA.
- **Nem todas as luzes aparecem:** instale um limit adjuster.
