# Giroflex VSL (Vehicle Siren Lights)

[English version](README_EN.md)

Giroflex personalizável para as viaturas do GTA San Andreas, com menu dentro do jogo.

## Funcionalidades

- **Giroflex por veículo:** grupos de luzes, coronas, ponto branco, flare, LEDs 3D, sombras no chão, luzes dinâmicas e reflexo
- **Padrões de piscar:** vários prontos, com várias cores e troca automática ou manual
- **Rotators:** peças do modelo que giram ou vão e voltam
- **Editor no jogo:** ajuste tudo pelo mouse e arraste os pontos direto no veículo
- **Sirenes e sons:** sirenes, buzinas, tons, rádio policial e eco, com os seus áudios
- **Controlador na tela:** painel de botões ou rádio de mão
- **Mais:** abordagem, NPCs dando passagem, opções de desempenho, menu em português ou inglês (e no formato do mobile, se preferir)

## Como instalar

Você precisa de:

- GTA SA **1.0 US**
- ASI Loader
- Modloader
- Open Limit Adjuster ou Fastman92 Limit Adjuster

Passos:

1. Baixe o .zip em [Releases](https://github.com/Danilo1301/giroflex-vsl-pc/releases)
2. Copie a pasta `GiroflexVSL` para dentro da sua pasta `modloader`

Se você usava a versão antiga, faça uma cópia dela e tire-a da `modloader` antes. As configurações de veículos da versão antiga podem não funcionar nesta.

**Áudios (opcional):** o mod não vem com sons. Coloque a `bass.dll` ([un4seen.com](https://www.un4seen.com)) ao lado do `GiroflexVSL.asi` e os seus arquivos em `data/audios` (há um `LEIA.txt` explicando em cada pasta).

## Como usar

| Tecla | Função |
|---|---|
| Ctrl + L | Abrir o menu (dentro de um veículo) |
| Ctrl + K | Controlador na tela |
| Ctrl + J | Ligar/desligar o giroflex |
| Ctrl + H | Trocar o tom da sirene |
| Ctrl + Z | Painel do grupo de luzes (padrão) |
| Ctrl + R | Recarregar os arquivos |

Com a sirene ligada, a buzina do jogo (H) toca a buzina da viatura.

As teclas de sirene, buzina e padrão vêm sem atribuição: configure em **Opções > Controlador**.

No menu:

- **Viatura:** liga o giroflex e a sirene e escolhe os grupos de luzes
- **Grupo:** ajusta as luzes, os pontos e os rotators
- **Som** e **Opções:** áudio, ajustes gerais, controlador e padrões

Segure o botão direito fora das janelas para girar a câmera. Arraste os marcadores para mover os pontos (com Shift, muda a altura). O menu salva sozinho ao ser fechado.

## Problemas

- **Luzes tortas ou giradas:** acontece com o SilentPatch. Use o script `Disable_SilentPatch_Corona_Rotation.cs` (precisa do CLEO).
- **Outros erros:** envie o arquivo `vehicle-siren-lights.log`, que fica ao lado do `.asi`.
