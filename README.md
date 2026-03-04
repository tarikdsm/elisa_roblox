# Projeto 02 - Jogo 3D Nativo para Windows

Este repositório contém a base de um jogo 3D nativo para Windows 11, compilado como `.exe`, com renderização acelerada por GPU usando **DirectX 11**.

## Objetivo do jogo

Criar um condomínio residencial em estilo visual inspirado no Roblox, com:

- 27 casas no total
- Lado esquerdo: área de lazer, piscina, quadra de tênis e depois 13 casas
- Lado direito: 14 casas
- Portaria com dois portões na entrada
- Rotatória no final da rua
- Casas médias, dois andares, estilo americano (sem muro frontal)
- Personagem jogável masculino

## Stack técnica

- Linguagem: **C++20**
- Janela e loop de aplicação: **Win32 API**
- Renderização 3D: **DirectX 11 (D3D11)**
- Organização de código: módulos (`App`, `Renderer`, `Scene`, `Layout`)
- Documentação técnica e diário de evolução no diretório `docs/`

## Estrutura

- `src/`: código-fonte da aplicação
- `tests/`: testes de consistência de layout
- `docs/arquitetura.md`: decisões técnicas e padrões
- `docs/plano-tecnico.md`: roadmap de implementação
- `docs/diario-de-codigo.md`: histórico de implementação/testes/debug

## Como abrir no Visual Studio 2022+

1. Instale o workload `Desktop development with C++`.
2. Abra `Projeto02Game.sln`.
3. Selecione `x64` e `Debug` (ou `Release`).
4. Compile (`Build Solution`) e execute (`F5`).

## Controles atuais (base)

- `W`, `A`, `S`, `D` ou setas direcionais: movimentação do personagem
- Mouse (movimento horizontal): rotação da visão/personagem (estilo FPS)
- `Espaço`: pulo
- `ESC`: fechar o jogo

## Estado atual

Versão inicial focada em:

- Infraestrutura de app nativa
- Inicialização de Direct3D 11
- Renderização 3D base com malhas primitivas e depth buffer
- Pipeline de materiais e texturas placeholder (pronto para troca por fotos reais)
- Modelo do condomínio (layout completo com 27 casas)
- Estrutura preparada para evolução para renderização de malhas, física e gameplay
