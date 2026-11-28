# Bruno EQ

Equalizador VST3 para Windows, construído em C++ com JUCE e CMake.

## O que esta primeira versão faz

- Processa o áudio recebido pela DAW com shelf de graves em 120 Hz, bell de médios em 1 kHz (Q 0,707) e shelf de agudos em 8 kHz.
- Cada banda oferece ganho de -12 a +12 dB. A saída também oferece -12 a +12 dB.
- O bypass encaminha o áudio sem aplicar equalização ou ganho de saída.
- Até seis pontos bell adicionais podem ser criados clicando no gráfico e ajustados arrastando. Cada ponto é um filtro real com frequência de 20 Hz a 20 kHz, ganho de -12 a +12 dB e Q 1,0.
- O gráfico mostra a resposta em frequência do EQ sobreposta a um analisador de espectro em tempo real, com eixo logarítmico de 20 Hz a 20 kHz e escala vertical em dBFS. O analisador usa FFT com janela Hann e suavização. O plugin mede o áudio roteado a ele pela DAW. O VST3 processa somente o áudio roteado para ele pelo host.
- Parâmetros são expostos ao host e salvos no estado do plugin.

## Dependências

- Windows 10 ou 11, Visual Studio 2022 com a carga de trabalho **Desenvolvimento para desktop com C++** e componente CMake.
- CMake 3.22 ou superior.
- Git e conexão com a internet no primeiro configure, para baixar JUCE 9.0.6.
- O formato VST3 SDK é fornecido pelo JUCE; não é necessário instalar outro SDK separadamente.

JUCE 9 é distribuído sob AGPLv3 ou licença comercial. Confira a licença aplicável antes de distribuir o plugin. Confira a licença aplicável ao distribuir o plugin.

## Compilar no Windows

No terminal na pasta do projeto:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target BrunoEQ_VST3
```

O bundle VST3 normalmente será criado em `build/BrunoEQ_artefacts/Release/VST3/Bruno EQ.vst3`. Abra as configurações de plugins da sua DAW, adicione essa pasta ou copie o bundle para `C:\\Program Files\\Common Files\\VST3` e faça uma nova varredura.

O alvo `BrunoEQ_Standalone` também pode ser compilado para uma verificação rápida sem DAW.

## Controles

Os knobs ajustam Bass, Mid, Treble e Output. Bypass fica no topo. Clique numa área vazia do gráfico para adicionar um ponto; arraste o ponto para alterar frequência e ganho. Há seis pontos extras disponíveis nesta versão.
