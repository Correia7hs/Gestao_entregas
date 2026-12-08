# GV LOGS – Gestão de Entregas

Sistema em **C** via terminal para gerenciar uma transportadora: motoristas, encomendas, rotas com cálculo de frete e relatórios de produtividade.

Projeto acadêmico do SENAI. Os dados ficam em arquivos `.csv` e `.txt`, sem banco de dados.

---

## Como executar

Feito para **Windows** (usa `<direct.h>`).

```bash
gcc entregas.c parametros.c -o entregas.exe -lm (para compilar).
```

```bash
.\entregas (para executar).
```

Se os acentos aparecerem errados, ative o UTF-8 antes:

Abra Configurações → Hora e idioma → Região → Configurações administrativas de idioma → Alterar localidade do sistema. A opção se chama "Beta: Usar Unicode UTF-8 para suporte de linguagem mundial", e o Windows pede para reiniciar depois. Após isso abra o VS CODE :)

ou execute esse comando:

```bash
chcp 65001
./entregas.exe
```

---

## Funcionalidades

| Módulo | Ações |
|---|---|
| **1. Motoristas** | Cadastrar, listar, atualizar (nome, veículo, placa ou status) e excluir |
| **2. Encomendas** | Cadastrar, listar, atualizar (cliente, origem, destino ou peso) e excluir da triagem |
| **3. Rotas** | Gerar rota, listar rotas de um motorista e atualizar o status das entregas |
| **4. Relatórios** | Produtividade de cada motorista, por rota |

### Fluxo típico

1. Cadastre encomendas: elas entram na triagem como `PENDENTE`.
2. Gere uma rota: escolha a cidade de destino, o motorista e a data, e vincule as encomendas. Elas saem da triagem e passam para `EM ROTA`, e o frete é calculado.
3. Atualize a rota: marque cada encomenda como `ENTREGUE`, `DEVOLVIDA` ou `INSUCESSO`. O relatório de produtividade é gerado a cada atualização.
4. Consulte a produtividade do motorista em **Relatórios**.

---

## Regras de negócio

| Regra | Detalhe |
|---|---|
| IDs | Automáticos: maior ID existente + 1, começando em 100 |
| Carga por veículo | Moto 50 kg · Carro 200 kg · Caminhão 1000 kg |
| Status do motorista | `ATIVO` (padrão), `INATIVO`, `SUSPENSO` |
| Status da encomenda | `PENDENTE` → `EM ROTA` → `ENTREGUE` / `DEVOLVIDA` / `INSUCESSO` |
| Status manual | O status da encomenda não é editado à mão, só muda pelo fluxo da rota |
| Rota | Um único destino por rota; a soma dos pesos não pode passar da carga do veículo |
| Exclusão de motorista | Só com status `SUSPENSO` e sem encomendas `EM ROTA`; o histórico (rotas e produtividade) é mantido |
| Renomear motorista | As pastas de rotas e produtividade são renomeadas junto; se falhar, nada é alterado |

### Frete

O galpão fica em **São Paulo**. A distância até o destino é calculada em linha reta (**fórmula de Haversine**) com as coordenadas de `capitais_brasil_1.csv`:

```
frete = (peso total / 100) × R$ 2,00 × distância (km)
```

Exemplo: 19,9 kg de São Paulo a Belo Horizonte (≈ 490,8 km) = **R$ 195,36**.
Só as **capitais brasileiras** são suportadas como destino.

### Produtividade

Calculada sobre as encomendas finalizadas (status diferente de `EM ROTA`):

```
% entregues = entregues / finalizadas × 100
```

O mesmo cálculo vale para devolvidas e insucessos.

---

## Estrutura

```
.
├── entregas.c              # main e menu principal
├── parametros.c            # implementação das funções
├── parametros.h            # structs, constantes e protótipos
├── motoristas.csv          # cadastro de motoristas
├── entregas_triagem.csv    # encomendas aguardando rota
├── capitais_brasil_1.csv   # coordenadas das capitais (frete)
├── rotas/<motorista>/<data>.csv          # encomendas da rota + linha FRETE
└── produtividade/<motorista>/<data>.txt  # relatório da rota
```

Pastas e arquivos principais são criados automaticamente na primeira execução. `troca.csv` e `multi.csv` são temporários, usados durante atualizações, exclusões e geração de rotas.

### Formato dos arquivos

```
# motoristas.csv
id;nome;veiculo;placa;carga_kg;status
100;Ana Souza;Moto;VGB-1108;50;ATIVO

# entregas_triagem.csv e arquivos de rota
id;cliente;origem;destino;peso;status
101;Rafael Mendes;Rio de Janeiro;Belo Horizonte;4.8;PENDENTE

# última linha de cada arquivo de rota
FRETE;195.36
```

---

## O que pratiquei neste projeto

- Uso de `struct` para representar motoristas, veículos e encomendas
- Leitura e escrita de arquivos (`fopen`, `fgets`, `fscanf`, `fprintf`)
- Atualização e exclusão de registros com arquivo temporário
- Criação de pastas com `_mkdir` (`<direct.h>`) e tratamento de erros com `errno` e `perror`
- Leitura do conteúdo de pastas com `opendir`, `readdir` e `closedir` (`<dirent.h>`)
- Cálculo de distância com a fórmula de Haversine (`<math.h>`)
- Validação de entradas do usuário
- Separação do código em funções e em arquivos (`.c` e `.h`)
