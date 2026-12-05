#include "parametros.h"
#include <stdio.h>
#include <direct.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <dirent.h>

const char *Veiculos[] = {"Moto", "Carro", "Caminhão"};                            // constante usada para atribuição do tipo do veiculo
const char *Status[] = {"ATIVO", "INATIVO", "SUSPENSO"};                           // consante usada para atribuição de status do motorista
const char *Status_encomenda[] = {"PENDENTE", "EM ROTA", "ENTREGUE", "DEVOLVIDA", "INSUCESSO"}; // constante usada para atribuição de status da encomenda
const float Carga[] = {50.0, 200.0, 1000.0};                                       // constante usada para a atribuição da carga máxima pelo tipo do veículo em KG
const float km_l[] = {60.0, 13.0, 5.0};                                            // Constante usada para definir km/l de cada tipo de veículo, dados são ficticios

/**
 * @brief Função para pausar
 */
void pausar()
{
    printf("\nPressione Enter para continuar...");
    getchar();
}

/**
 * @brief Limpa a tela e posiciona o cursor no topo
 */
void limpar_tela()
{
    printf("\033[2J\033[H");
}

/**
 * @brief Limpa apenas uma linha
 */
void limpar_linha()
{
    printf("\033[1A\r\033[2K");
}

/**
 * @brief Função para limpar o buffer deixar pelo scanf
 */
void limpar_buffer()
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
    {
    }
}

/**
 * @brief Garante a criação de pastas
 *
 * Caso as pastas não estejam criadas assim que o progama inicia, a função identifica e cria as pastas
 *
 */
void garantir_pastas()
{

    if (_mkdir(PASTA_ROTAS) != 0 && errno != EEXIST)
    {
        perror(PASTA_ROTAS);
    }
    if (_mkdir(PASTA_PRODUTIVIDADE) != 0 && errno != EEXIST)
    {
        perror(PASTA_PRODUTIVIDADE);
    }
}

/**
 * @brief Função para acessar pastas
 *
 * A função acessa as pastas por tipo 1 = Pasta Rotas, 2 Pasta Produtividade.
 *  A função é uma extensão da função de cadastro para rotas
 */
void acessar_pasta(int pasta, const char *motorista, const char *data)
{
    char destino[MAX_NOME];
    char pasta_motorista[LINHA];

    if (pasta == 1)
    {
        snprintf(pasta_motorista, sizeof(pasta_motorista), "%s/%s", PASTA_ROTAS, motorista);

        if (_mkdir(pasta_motorista) != 0 && errno != EEXIST)
        {
            perror("Não foi possível criar a pasta do motorista");
            return;
        }

        snprintf(destino, sizeof(destino), "%s/%s.csv", pasta_motorista, data);
        remove(destino);
        if (rename(ARQUIVO_MULTIUSO, destino) != 0)
        {
            perror("Erro ao mover a rota");
        }
    }
    else if (pasta == 2)
    {
        snprintf(pasta_motorista, sizeof(pasta_motorista), "%s/%s", PASTA_PRODUTIVIDADE, motorista);

        if (_mkdir(pasta_motorista) != 0 && errno != EEXIST)
        {
            perror("Não foi possível criar a pasta do motorista");
            return;
        }

        // O relatório de produtividade é um .txt e é reescrito a cada atualização da rota,
        // por isso o arquivo antigo (se existir) é removido antes, já que o rename não sobrescreve no Windows
        snprintf(destino, sizeof(destino), "%s/%s.txt", pasta_motorista, data);
        remove(destino);
        if (rename(ARQUIVO_MULTIUSO, destino) != 0)
        {
            perror("Erro ao mover o relatório de produtividade");
        }
    }
}

/**
 *@brief Garante a criação de arquivos
 *
 * Caso os arquivos não estejam criados assim que o progama inicia, a função identifica e cria os arquivos
 */
void garantir_arquivos()
{
    FILE *motorista = fopen(ARQUIVO_MOTORISTA, "r");
    FILE *entregatr = fopen(ARQUIVO_ENTREGASTR, "r");

    if (motorista == NULL)
    {
        motorista = fopen(ARQUIVO_MOTORISTA, "w");
        if (motorista != NULL)
        {
            fprintf(motorista, "id;nome;veiculo;placa;carga_kg;status\n");
        }
        else
            perror(ARQUIVO_MOTORISTA);
    }
    if (entregatr == NULL)
    {
        entregatr = fopen(ARQUIVO_ENTREGASTR, "w");
        if (entregatr != NULL)
        {
            fprintf(entregatr, "id;cliente;origem;destino;peso;status\n");
        }
        else
            perror(ARQUIVO_ENTREGASTR);
    }

    if (motorista != NULL)
        fclose(motorista);
    if (entregatr != NULL)
        fclose(entregatr);
}

/**
 * @brief Função para criar próximo id
 *
 * A função localiza o maior id dentro do arquivo, e retorna um id novo com base em: maior id + 1.
 * Se não possuir nenhum registro no arquivo, a função retorna 99 + 1, onde será o primeiro id.
 *
 */
int proximo_id(const char *arquivo_c)
{
    FILE *arquivo = fopen(arquivo_c, "r");
    if (arquivo == NULL)
    {
        return 100; // arquivo ainda não existe
    }

    char linha[300];
    int id;
    int maior = 99;

    if (fgets(linha, sizeof(linha), arquivo) == NULL)
    {
        fclose(arquivo);
        return 100; // arquivo vazio
    }

    while (fgets(linha, sizeof(linha), arquivo) != NULL)
    {
        if (sscanf(linha, "%d;", &id) == 1 && id > maior)
        {
            maior = id;
        }
    }

    fclose(arquivo);
    return maior + 1;
}

/**
 * @brief Função para relacionar o id do motorista com seu nome
 *
 * A função recebe o id do motorista e pesquisa seu id no arquivo de motoristas, retornando seu nome
 */
const char *relacionar_id_motorista(int id)
{
    Motorista m;
    char linha[LINHA];
    static char nome[MAX_NOME];
    nome[0] = '\0';

    FILE *motorista = fopen(ARQUIVO_MOTORISTA, "r");
    if (motorista == NULL)
        return nome;

    fgets(linha, sizeof(linha), motorista); // pula o cabeçalho

    while (fscanf(motorista, "%d;%79[^;];%14[^;];%14[^;];%f;%14[^\n]\n", &m.id, m.nome, m.v.tipo_veiculo, m.v.placa, &m.v.carga_max, m.status) == 6)
    {
        if (id == m.id)
        {
            strcpy(nome, m.nome);
            break;
        }
    }
    fclose(motorista);
    return nome;
}

/**
 * @brief Função para filtrar as encomendas por cidade
 *
 * A função recebe uma cidade como referência, abre o arquivo de triagem das entregas e filtra as entregas
 * que são compatíveis com aquela cidade recebida pela função
 * A função é uma extensão da função de cadastro para rotas.
 */
void relacionar_rotas_cidades(const char *cidade, const Motorista *m, const char *data)
{
    Entrega e;
    FILE *entregatr = fopen(ARQUIVO_ENTREGASTR, "r");
    FILE *multi = fopen(ARQUIVO_MULTIUSO, "w");
    FILE *troca = fopen(ARQUIVO_TROCA, "w");
    float peso_atual = 0;
    char linha[LINHA];
    int id = 1;
    int trocou = 0; // Houve troca de arquivo? 0 =  Não, 1 = Sim
    int achou = 0;  // 0 = Não encontrou, 1 = Encontrou
    int repete = 1; // 0 = Não, 1 = Sim

    if (entregatr == NULL)
    {
        perror("Não foi possível abrir o arquivo 'e ntregastr.csv'");
        return;
    }
    if (multi == NULL)
    {
        perror("Não foi possível abrir o arquivo 'multi.csv'");
        return;
    }
    if (troca == NULL)
    {
        perror("Não foi possível abrir o arquivo 'troca.csv'");
        return;
    }

    fgets(linha, sizeof(linha), entregatr); // pula o cabeçalho
    fputs(linha, multi);                    // copia o cabeçalho para o arquivo multi-uso
    fputs(linha, troca);                    // copia o cabeçalho para o arquivo de troca

    while (id != 0)
    {
        printf("---------------------------------------------------\n"
               "|Motorista: %s\n"
               "|Veículo: %s\n"
               "|Carga restante comportada: %.1f\n"
               "----------------------------------------------------\n",
               (*m).nome, (*m).v.tipo_veiculo, (*m).v.carga_max - peso_atual);
        while (fscanf(entregatr, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]\n", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6)
        {
            if (strcmp(e.destino, cidade) == 0)
            {
                printf(" ENTREGA #%d\n", e.id);
                printf("----------------------------------------\n");
                printf(" Cliente : %s\n", e.cliente);
                printf(" Origem  : %s\n", e.origem);
                printf(" Destino : %s\n", e.destino);
                printf(" Peso    : %.1f kg\n", e.peso);
                printf(" Status  : %s\n", e.status);
                printf("========================================\n");
                achou += 1;
            }
        }
        rewind(entregatr);
        fgets(linha, sizeof(linha), entregatr); // pula o cabeçalho

        if (achou == 0)
        {
            printf("Não possuem encomendas com destino para %s :(\n", cidade);
            sleep(3);
            fclose(entregatr);
            fclose(multi);
            fclose(troca);
            remove(ARQUIVO_TROCA);

            if (trocou == 0)
            {
                remove(ARQUIVO_MULTIUSO); // nada foi atrelado, não há rota
                return;
            }
            break;
        }

        while (repete == 1)
        {
            achou = 0; // reutilizando a variável
            printf("Digite o ID da encomenda que deseja atrelar ao motorista (Digite 0 se quiser parar):");
            scanf(" %d", &id);
            if (id == 0)
            {
                if (trocou == 0)
                { /*Se não houve nenhuma escolha de encomenda para atrelar ao motorista, os arquivos "troca.csv"
                  e "multi.csv são inúteis(podem ser apagados)"*/
                    fclose(entregatr);
                    fclose(multi);
                    fclose(troca);
                    remove(ARQUIVO_TROCA);
                    remove(ARQUIVO_MULTIUSO);
                    return;
                }
                else{
                    break;
                }
            }
            while (fscanf(entregatr, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]\n", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6)
            {
                if (id == e.id)
                {
                    achou = 1;
                    if (peso_atual + e.peso > (*m).v.carga_max && (strcmp(e.destino, cidade) == 0))
                    {
                        rewind(entregatr);
                        fgets(linha, sizeof(linha), entregatr); // pula o cabeçalho
                        printf("Carga máxima excedida!");
                        sleep(3);
                        limpar_linha();
                        repete = 1;
                    }
                    else if (peso_atual + e.peso > (*m).v.carga_max && (strcmp(e.destino, cidade) != 0))
                    {
                        rewind(entregatr);
                        fgets(linha, sizeof(linha), entregatr); // pula o cabeçalho
                        printf("Carga máxima excedida!\n"
                               "Selecione uma encomenda com destino a %s",
                               cidade);
                        sleep(3);
                        limpar_linha();
                        repete = 1;
                    }
                    else if (strcmp(e.destino, cidade) != 0)
                    {
                        rewind(entregatr);
                        fgets(linha, sizeof(linha), entregatr); // pula o cabeçalho
                        printf("Selecione uma encomenda com destino a %s", cidade);
                        limpar_linha();
                        sleep(3);
                        repete = 1;
                    }
                    else
                    {
                        rewind(entregatr);
                        fgets(linha, sizeof(linha), entregatr); // pula o cabeçalho
                        achou = 1;
                        repete = 0;
                    }
                    break; // independente de qual condição cair, o 'break;' sai do laço e a variável 'repete' decide o próximo passo
                }
            }
            if (achou == 0)
            {
                rewind(entregatr);
                fgets(linha, sizeof(linha), entregatr); // pula o cabeçalho
                printf("Encomenda não encontrada!");
                sleep(3);
                limpar_linha();
                repete = 1;
            }
        }

        while (fscanf(entregatr, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]\n", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6)
        {
            if (id == e.id)
            { //"multi.csv" irá virar o arquivo da rota
                strcpy(e.status, Status_encomenda[1]);
                fprintf(multi, "%d;%s;%s;%s;%.1f;%s\n", e.id, e.cliente, e.origem, e.destino, e.peso, e.status);
                peso_atual += e.peso;
                trocou += 1;
                repete = 1;
                achou = 0; // Necessário caso seja a última encomenda, e na volta não restem mais encomendas
            }
            else
            { // tira do arquivo de triagem a encomenda selecionada e o resto passa para o arquivo de troca
                fprintf(troca, "%d;%s;%s;%s;%.1f;%s\n", e.id, e.cliente, e.origem, e.destino, e.peso, e.status);
            }
        }

        if (id == 0)
        { // Necessário para sair do while caso o usuário queira sair da função com pelo menos 1 encomenda atrelada ao motorista
            fclose(entregatr);
            fclose(multi);
            fclose(troca);
            remove(ARQUIVO_TROCA);
            break;
        }
        else
        {
            fclose(entregatr);
            fclose(troca);
            remove(ARQUIVO_ENTREGASTR);
            rename(ARQUIVO_TROCA, ARQUIVO_ENTREGASTR);
            troca = fopen(ARQUIVO_TROCA, "w");
            entregatr = fopen(ARQUIVO_ENTREGASTR, "r");
            fgets(linha, sizeof(linha), entregatr);
            fputs(linha, troca);
            limpar_tela();
        }
    }
    
    // Calcula o frete e escreve no fim do arquivo da rota (que ainda está em "multi.csv")
    // Distância: fórmula de haversine entre São Paulo (galpão da GV LOGS) e a cidade de destino,
    // com as coordenadas lidas do arquivo de capitais.
    // Frete = (peso total da rota / 100) x 2 (R$ a cada 100 kg) x distância em km
    
    FILE *capitais = fopen(ARQUIVO_CAPITAIS, "r");
    FILE *rota = fopen(ARQUIVO_MULTIUSO, "a");
    char nome_capital[MAX_NOME];
    double lat, lon;
    double lat_sp = 0, lon_sp = 0, lat_dest = 0, lon_dest = 0;
    int achou_sp = 0, achou_dest = 0;

    if (capitais != NULL){
        fgets(linha, sizeof(linha), capitais); // pula o cabeçalho
        while (fgets(linha, sizeof(linha), capitais) != NULL){
            if (sscanf(linha, "%79[^,],%*[^,],%*[^,],%lf,%lf", nome_capital, &lat, &lon) == 3) {
                if (strcmp(nome_capital, "São Paulo") == 0){
                        lat_sp = lat;
                        lon_sp = lon;
                        achou_sp = 1;
                    }
                    if (strcmp(nome_capital, cidade) == 0)
                    {
                        lat_dest = lat;
                        lon_dest = lon;
                        achou_dest = 1;
                    }
                }
            }
            fclose(capitais);
        }

        if (rota != NULL)
        {
            if (achou_sp && achou_dest)
            {
                const double pi = 3.14159265358979323846;
                const double raio_terra = 6371.0; // km
                double dlat = (lat_dest - lat_sp) * pi / 180.0;
                double dlon = (lon_dest - lon_sp) * pi / 180.0;
                double a = sin(dlat / 2) * sin(dlat / 2) + cos(lat_sp * pi / 180.0) * cos(lat_dest * pi / 180.0) * sin(dlon / 2) * sin(dlon / 2);
                double km = 2.0 * raio_terra * asin(sqrt(a));
                double frete = (peso_atual / 100.0) * 2.0 * km;

                fprintf(rota, "FRETE;%.2f\n", frete);
                printf("Frete da rota: R$ %.2f (%.1f km desde São Paulo, carga de %.1f kg)\n", frete, km, peso_atual);
            }
            else
            {
                fprintf(rota, "FRETE;nao calculado\n");
                printf("Não foi possível calcular o frete: '%s' não está no arquivo de capitais.\n", cidade);
            }
            fclose(rota);
        }

    acessar_pasta(1, (*m).nome, data);
}

/**
 * @brief Função de cadastro global
 *
 * A função funcionará por tipos, onde, 1 = Motorista, 2 = Encomenda, 3 = Rotas
 *
 */
void cadastro(int objeto)
{
    int opcao;
    switch (objeto)
    {
    case 1:
    {
        // cadastro do motorista
        Motorista m;

        FILE *motorista = fopen(ARQUIVO_MOTORISTA, "a"); // modo append para acrescentar ao final do arquivo
        if (motorista == NULL)
            return;

        printf("Digite o nome do motorista\n");
        scanf(" %79[^\n]", m.nome);
        do
        {
            printf("Qual a categoria do seu veículo?\n"
                   "1 - Moto\n"
                   "2 - Carro\n"
                   "3 - Caminhão\n");
            if (scanf(" %d", &opcao) != 1)
            {
                limpar_buffer();
                continue;
            }
            else
            {
                strcpy(m.v.tipo_veiculo, Veiculos[opcao - 1]);
                m.v.carga_max = Carga[opcao - 1];
            }
        } while (opcao < 1 || opcao > 3);
        printf("Digite a placa do Veículo (Ex: VGB-1108)\n");
        scanf(" %14[^\n]", m.v.placa);

        m.id = proximo_id(ARQUIVO_MOTORISTA);
        strcpy(m.status, Status[0]); // Status ativo padrão para cada motorista novo cadastrado

        fprintf(motorista, "%d;%s;%s;%s;%.1f;%s\n", m.id, m.nome, m.v.tipo_veiculo, m.v.placa, m.v.carga_max, m.status);
        fclose(motorista);
        sleep(3);
        limpar_tela();
        break;
    }
    case 2:
    {
        // triagem da encomenda
        Entrega e;

        FILE *entregatr = fopen(ARQUIVO_ENTREGASTR, "a"); // modo append para acrescentar no final do arquivo
        if (entregatr == NULL)
            return;

        printf("Digite o nome do cliente\n");
        scanf(" %79[^\n]", e.cliente);

        printf("Digite a origem da encomenda\n");
        scanf(" %79[^\n]", e.origem);

        printf("Digite o destino da encomenda\n");
        scanf(" %79[^\n]", e.destino);

        printf("Digite o peso da encomenda\n");
        scanf(" %f", &e.peso);

        e.id = proximo_id(ARQUIVO_ENTREGASTR);
        strcpy(e.status, Status_encomenda[0]);

        fprintf(entregatr, "%d;%s;%s;%s;%.1f;%s\n", e.id, e.cliente, e.origem, e.destino, e.peso, e.status);
        fclose(entregatr);
        sleep(3);
        limpar_tela();
        break;
    }
    case 3:
    {
        // Função para gerar rotas
        Motorista m;
        char cidade[MAX_NOME];
        char data[MENOR];
        char linha[LINHA];
        int condutor;

        printf("Digite a cidade de destino\n");
        scanf(" %79[^\n]", cidade);

        limpar_tela();
        listar(1);
        printf("Digite o id do motorista que deseja alocar a rota (Digite 0 se não o achou) \n");
        scanf(" %d", &condutor);
        if (condutor == 0)
        {
            limpar_tela();
            cadastro(1);
            condutor = proximo_id(ARQUIVO_MOTORISTA) - 1;
        }
        limpar_tela();
        printf("Data da rota (Ex: 29-08-2006)\n");
        scanf(" %14[^\n]", data);

        FILE *motorista = fopen(ARQUIVO_MOTORISTA, "r");
        if (motorista == NULL)
        {
            perror("Não foi possível abrir o arquivo 'motoristas.csv'");
            return;
        }

        fgets(linha, sizeof(linha), motorista);//Pula cabeçalho
        while(fscanf(motorista, "%d;%79[^;];%14[^;];%14[^;];%f;%14[^\r\n]\n", &m.id, m.nome, m.v.tipo_veiculo, m.v.placa, &m.v.carga_max, m.status) == 6)
        {
            if (condutor == m.id)
                break; // A função para quando encontra o motorista, então a struct está preenchida com as informações do motorista
        }
        fclose(motorista);
        limpar_tela();

        relacionar_rotas_cidades(cidade, &m, data); // terminar a função de calcular frete
        sleep(3);
        limpar_tela();

        break;
    }
    }
}

/**
 * @brief Função de listar global
 *
 * A função funcionará por tipos, onde, 1 = Motorista, 2 = Encomenda, 3 = Rotas, 4 = Produtividade
 */
void listar(int objeto)
{
    char linha[LINHA];
    switch (objeto)
    {
    case 1:
    {
        Motorista m;

        FILE *motorista = fopen(ARQUIVO_MOTORISTA, "r");
        if (motorista == NULL){
            printf("Não foi possível abrir o arquivo '%s.csv'", ARQUIVO_MOTORISTA);
            return;
        }
        fgets(linha, sizeof(linha), motorista);//Pula o cabeçalho

        while (fscanf(motorista, "%d;%79[^;];%14[^;];%14[^;];%f;%14[^\r\n]\n", &m.id, m.nome, m.v.tipo_veiculo, m.v.placa, &m.v.carga_max, m.status) == 6)
        {

            printf("\n========================================\n");
            printf(" MOTORISTA #%d\n", m.id);
            printf("----------------------------------------\n");
            printf(" Nome         : %s\n", m.nome);
            printf(" Veículo      : %s\n", m.v.tipo_veiculo);
            printf(" Placa        : %s\n", m.v.placa);
            printf(" Carga máxima : %.1f kg\n", m.v.carga_max);
            printf(" Status       : %s\n", m.status);
            printf("========================================\n");
        }

        limpar_buffer();
        fclose(motorista);
        pausar();
        limpar_tela();
    }
    break;

    case 2:
    {
        Entrega e;

        FILE *entregatr = fopen(ARQUIVO_ENTREGASTR, "r");
        if (entregatr == NULL)
            return;

        fgets(linha, sizeof(linha), entregatr);

        while (fscanf(entregatr, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]\n", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6)
        {
            printf("\n========================================\n");
            printf(" ENTREGA #%d\n", e.id);
            printf("----------------------------------------\n");
            printf(" Cliente : %s\n", e.cliente);
            printf(" Origem  : %s\n", e.origem);
            printf(" Destino : %s\n", e.destino);
            printf(" Peso    : %.1f kg\n", e.peso);
            printf(" Status  : %s\n", e.status);
            printf("========================================\n");
        }

        limpar_buffer();
        fclose(entregatr);
        pausar();
        limpar_tela();
    }
    break;

    case 3:
    {
        // Lista as rotas de um motorista: destino, quantidade de encomendas, frete e situação
        Entrega e;
        char nome[MAX_NOME];
        char pasta[LINHA];
        char caminho[LINHA];
        char data_rota[MAX_NOME];
        char destino_rota[MAX_NOME];
        char frete[40];
        float valor_frete;
        int id;
        int total_rotas = 0;
        DIR *dir;
        struct dirent *item;

        listar(1);
        printf("Digite o ID do motorista que você quer ver as rotas\n");
        if (scanf(" %d", &id) != 1)
            id = 0;

        strcpy(nome, relacionar_id_motorista(id));
        snprintf(pasta, sizeof(pasta), "%s/%s", PASTA_ROTAS, nome);

        if (nome[0] == '\0')
        {
            printf("Nenhum motorista encontrado com o ID %d.\n", id);
        }
        else if ((dir = opendir(pasta)) == NULL)
        {
            printf("O motorista %s ainda não possui rotas.\n", nome);
        }
        else
        {
            printf("\nRotas de %s:\n", nome);
            while ((item = readdir(dir)) != NULL)
            {
                size_t tam = strlen(item->d_name);
                int qtd = 0;
                int em_rota = 0; // 1 = alguma encomenda ainda está EM ROTA
                FILE *rota;

                if (tam < 5 || strcmp(item->d_name + tam - 4, ".csv") != 0)
                    continue; // só interessam os arquivos de rota (.csv)

                snprintf(caminho, sizeof(caminho), "%s/%s", pasta, item->d_name);
                rota = fopen(caminho, "r");
                if (rota == NULL)
                    continue;

                snprintf(data_rota, sizeof(data_rota), "%.*s", (int)(tam - 4), item->d_name);
                destino_rota[0] = '\0';
                frete[0] = '\0';

                fgets(linha, sizeof(linha), rota); // pula o cabeçalho
                while (fgets(linha, sizeof(linha), rota) != NULL)
                {
                    if (sscanf(linha, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6)
                    {
                        if (qtd == 0)
                            strcpy(destino_rota, e.destino); // todas as encomendas da rota têm o mesmo destino
                        qtd++;
                        if (strcmp(e.status, Status_encomenda[1]) == 0)
                            em_rota = 1;
                    }
                    else if (strncmp(linha, "FRETE;", 6) == 0)
                    {
                        sscanf(linha + 6, "%39[^\r\n]", frete);
                    }
                }
                fclose(rota);

                printf("\n========================================\n");
                printf(" ROTA %s\n", data_rota);
                printf("----------------------------------------\n");
                printf(" Destino     : %s\n", destino_rota);
                printf(" Encomendas  : %d\n", qtd);
                if (sscanf(frete, "%f", &valor_frete) == 1)
                    printf(" Frete       : R$ %.2f\n", valor_frete);
                else if (frete[0] != '\0')
                    printf(" Frete       : %s\n", frete);
                printf(" Situação    : %s\n", em_rota ? "EM ANDAMENTO" : "CONCLUÍDA");
                printf("========================================\n");
                total_rotas++;
            }
            closedir(dir);

            if (total_rotas == 0)
                printf("O motorista %s ainda não possui rotas.\n", nome);
        }

        limpar_buffer();
        pausar();
        limpar_tela();
    }
    break;

    case 4:
    {
        // Lista os arquivos de produtividade (um por rota finalizada) do motorista escolhido
        char nome[MAX_NOME];
        char pasta[LINHA];
        char caminho[LINHA];
        int id;
        int total_arquivos = 0;
        DIR *dir;
        struct dirent *item;

        listar(1);
        printf("Digite o ID do motorista que você quer ver a produtividade\n");
        if (scanf(" %d", &id) != 1)
            id = 0;

        strcpy(nome, relacionar_id_motorista(id));
        snprintf(pasta, sizeof(pasta), "%s/%s", PASTA_PRODUTIVIDADE, nome);

        if (nome[0] == '\0')
        {
            printf("Nenhum motorista encontrado com o ID %d.\n", id);
        }
        else if ((dir = opendir(pasta)) == NULL)
        {
            printf("O motorista %s ainda não possui relatórios de produtividade.\n", nome);
        }
        else
        {
            printf("\nProdutividade de %s:\n", nome);
            while ((item = readdir(dir)) != NULL)
            {
                size_t tam = strlen(item->d_name);
                FILE *prod;

                if (tam < 5 || strcmp(item->d_name + tam - 4, ".txt") != 0)
                    continue; // só interessam os arquivos de produtividade (.txt)

                snprintf(caminho, sizeof(caminho), "%s/%s", pasta, item->d_name);
                prod = fopen(caminho, "r");
                if (prod == NULL)
                    continue;

                printf("\n========================================\n");
                printf(" ROTA %.*s\n", (int)(tam - 4), item->d_name);
                printf("----------------------------------------\n");
                while (fgets(linha, sizeof(linha), prod) != NULL)
                    printf(" %s", linha);
                printf("========================================\n");
                fclose(prod);
                total_arquivos++;
            }
            closedir(dir);

            if (total_arquivos == 0)
                printf("O motorista %s ainda não possui relatórios de produtividade.\n", nome);
        }

        limpar_buffer();
        pausar();
        limpar_tela();
    }
    break;
    }
}

/**
 * @brief Função de atualizar global
 * 
 *  A função funcionará por tipos, onde, 1 = Motorista, 2 = Encomenda, 3 = Rotas
 *
 */
void atualizar(int objeto){
    char linha[LINHA];
    int opcao = 0;
    switch (objeto)
    {
        case 1:{
            Motorista m;
            int id;
            int encontrado = 0;
            int falhou = 0;
            int novo_tipo = 0;
            int novo_status = 0;
            char nome_antigo[80];
            char novo_texto[80];

            listar(1);
            printf("Digite o ID do motorista que você quer atualizar\n");
            scanf(" %d", &id);

            FILE *motorista = fopen(ARQUIVO_MOTORISTA, "r");
            FILE *troca = fopen(ARQUIVO_TROCA, "w");
            if(motorista == NULL || troca == NULL){
                printf("Não foi possível abrir os arquivos do motorista!\n");
                if(motorista != NULL) fclose(motorista);
                if(troca != NULL){
                    fclose(troca);
                    remove(ARQUIVO_TROCA);
                }
                break;
            }

            // Procura o motorista, guarda o nome antigo e mostra os dados atuais
            fgets(linha, sizeof(linha), motorista); // pula o cabeçalho
            while (fscanf(motorista, "%d;%79[^;];%14[^;];%14[^;];%f;%14[^\r\n]\n", &m.id, m.nome, m.v.tipo_veiculo, m.v.placa, &m.v.carga_max, m.status) == 6){
                if(id == m.id){
                    encontrado = 1;
                    strcpy(nome_antigo, m.nome);
                    printf("\n========================================\n");
                    printf(" MOTORISTA #%d\n", m.id);
                    printf("----------------------------------------\n");
                    printf(" Nome         : %s\n", m.nome);
                    printf(" Veículo      : %s\n", m.v.tipo_veiculo);
                    printf(" Placa        : %s\n", m.v.placa);
                    printf(" Carga máxima : %.1f kg\n", m.v.carga_max);
                    printf(" Status       : %s\n", m.status);
                    printf("========================================\n");
                    break;
                }
            }

            if(!encontrado){
                fclose(motorista);
                fclose(troca);
                remove(ARQUIVO_TROCA);
                printf("Nenhum motorista encontrado com o ID %d.\n", id);
                break;
            }

            do{
                printf("Qual informação você deseja mudar?\n"
                       "1 - Nome\n"
                       "2 - Categoria do veículo (a carga máxima muda junto)\n"
                       "3 - Placa\n"
                       "4 - Status\n");
                if(scanf(" %d", &opcao) != 1){
                    limpar_buffer();
                    opcao = 0;
                }
                if(opcao < 1 || opcao > 4){
                    printf("Digite uma opção válida!");
                    sleep(3);
                    limpar_tela();
                }
            }while(opcao < 1 || opcao > 4);

            // Pede o novo valor conforme a opção escolhida
            switch (opcao){
                case 1:
                    printf("Digite o novo nome do motorista: ");
                    scanf(" %79[^\n]", novo_texto);
                    break;
                case 2:
                    do{
                        printf("Qual a nova categoria do veículo?\n"
                               "1 - Moto\n"
                               "2 - Carro\n"
                               "3 - Caminhão\n");
                        if(scanf(" %d", &novo_tipo) != 1){
                            limpar_buffer();
                            novo_tipo = 0;
                        }
                    }while(novo_tipo < 1 || novo_tipo > 3);
                    break;
                case 3:
                    printf("Digite a nova placa do veículo (Ex: VGB-1108): ");
                    scanf(" %14[^\n]", novo_texto);
                    break;
                case 4:
                    do{
                        printf("Qual o novo status do motorista?\n"
                               "1 - ATIVO\n"
                               "2 - INATIVO\n"
                               "3 - SUSPENSO\n");
                        if(scanf(" %d", &novo_status) != 1){
                            limpar_buffer();
                            novo_status = 0;
                        }
                    }while(novo_status < 1 || novo_status > 3);
                    break;
            }

            rewind(motorista);
            fgets(linha, sizeof(linha), motorista); // lê o cabeçalho
            fputs(linha, troca);                    // e copia para o arquivo de troca

            while (fscanf(motorista, "%d;%79[^;];%14[^;];%14[^;];%f;%14[^\r\n]\n", &m.id, m.nome, m.v.tipo_veiculo, m.v.placa, &m.v.carga_max, m.status) == 6){
                if(m.id == id){
                    switch (opcao){
                        case 1: strcpy(m.nome, novo_texto); break;
                        case 2:
                            strcpy(m.v.tipo_veiculo, Veiculos[novo_tipo - 1]);
                            m.v.carga_max = Carga[novo_tipo - 1];
                            break;
                        case 3: strcpy(m.v.placa, novo_texto); break;
                        case 4: strcpy(m.status, Status[novo_status - 1]); break;
                    }
                }
                fprintf(troca, "%d;%s;%s;%s;%.1f;%s\n", m.id, m.nome, m.v.tipo_veiculo, m.v.placa, m.v.carga_max, m.status);
            }

            fclose(motorista);
            fclose(troca);

            // Se o nome mudou, as pastas de rotas e de produtividade do motorista precisam ser renomeadas também
            if(opcao == 1 && strcmp(nome_antigo, novo_texto) != 0){
                char caminho_antigo[LINHA];
                char caminho_novo[LINHA];
                int renomeou_rotas = 0;
                snprintf(caminho_antigo, sizeof(caminho_antigo), "%s/%s", PASTA_ROTAS, nome_antigo);
                snprintf(caminho_novo, sizeof(caminho_novo), "%s/%s", PASTA_ROTAS, novo_texto);

                // Só renomeia se o motorista já tiver pasta de rotas
                if(access(caminho_antigo, F_OK) == 0){
                    if(rename(caminho_antigo, caminho_novo) != 0){
                        perror("Erro ao renomear a pasta de rotas do motorista");
                        falhou = 1;
                    } else {
                        renomeou_rotas = 1;
                    }
                }

                // Mesma lógica para a pasta de produtividade (só a pasta é renomeada)
                if(!falhou){
                    snprintf(caminho_antigo, sizeof(caminho_antigo), "%s/%s", PASTA_PRODUTIVIDADE, nome_antigo);
                    snprintf(caminho_novo, sizeof(caminho_novo), "%s/%s", PASTA_PRODUTIVIDADE, novo_texto);

                    if(access(caminho_antigo, F_OK) == 0){
                        if(rename(caminho_antigo, caminho_novo) != 0){
                            perror("Erro ao renomear a pasta de produtividade do motorista");
                            falhou = 1;

                            // Desfaz o rename da pasta de rotas para não ficar nada pela metade
                            if(renomeou_rotas){
                                snprintf(caminho_antigo, sizeof(caminho_antigo), "%s/%s", PASTA_ROTAS, novo_texto);
                                snprintf(caminho_novo, sizeof(caminho_novo), "%s/%s", PASTA_ROTAS, nome_antigo);
                                rename(caminho_antigo, caminho_novo);
                            }
                        }
                    }
                }
            }

            if(falhou){
                remove(ARQUIVO_TROCA);
                printf("Atualização cancelada, nenhum dado foi alterado.\n");
            } else {
                remove(ARQUIVO_MOTORISTA);
                rename(ARQUIVO_TROCA, ARQUIVO_MOTORISTA);
                printf("Motorista #%d atualizado com sucesso!\n", id);
            }
            sleep(3);
            limpar_tela();
            break;
        }

        case 2:{
            Entrega e;
            int id;
            listar(2);
            printf("Digite o ID da encomenda que você quer atualizar\n");
            scanf(" %d", &id);

            FILE *entregatr = fopen(ARQUIVO_ENTREGASTR, "r");
            FILE *troca = fopen(ARQUIVO_TROCA, "w");
            if(entregatr == NULL){
                printf("Não foi possível abrir o arquivo '%s.csv'", ARQUIVO_ENTREGASTR);
            }
            if(troca == NULL){
                printf("Não foi possível abrir o arquivo '%s.csv'", ARQUIVO_TROCA);
            }

            while (fscanf(entregatr, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]\n", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6){
                if(id == e.id){
                    printf("\n========================================\n");
                    printf(" ENTREGA #%d\n", e.id);
                    printf("----------------------------------------\n");
                    printf(" Cliente : %s\n", e.cliente);
                    printf(" Origem  : %s\n", e.origem);
                    printf(" Destino : %s\n", e.destino);
                    printf(" Peso    : %.1f kg\n", e.peso);
                    printf(" Status  : %s\n", e.status);
                    printf("========================================\n");
                }
            }
            do{
             printf("Qual informação você deseja mudar?\n"
                    "1 - Cliente\n"
                    "2 - Origem\n"
                    "3 - Destino\n"
                    "4 - Peso\n"
                    "Obs: O status é atualizado conforme seu fluxo postal\n");
             scanf(" %d", &opcao);
             if(opcao < 1 || opcao > 4){ 
                 printf("Digite uma opção válida!");
                 sleep(3);
                 limpar_tela();
                }
            }while(opcao < 1 || opcao > 4);

            char novo_texto[80];
            float novo_peso = 0;
            int encontrado = 0;

            // Pede o novo valor conforme a opção escolhida
            switch (opcao){
                case 1:
                    printf("Digite o novo nome do cliente: ");
                    scanf(" %79[^\n]", novo_texto);
                    break;
                case 2:
                    printf("Digite a nova origem: ");
                    scanf(" %79[^\n]", novo_texto);
                    break;
                case 3:
                    printf("Digite o novo destino: ");
                    scanf(" %79[^\n]", novo_texto);
                    break;
                case 4:
                    do{
                        printf("Digite o novo peso (kg): ");
                        scanf(" %f", &novo_peso);
                        if(novo_peso <= 0){
                            printf("O peso deve ser maior que zero!\n");
                        }
                    }while(novo_peso <= 0);
                    break;
            }

            //volta ao início
            rewind(entregatr);

            // Copia tudo para o arquivo de troca, alterando só a entrega escolhida
            while (fscanf(entregatr, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]\n", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6){
                if(e.id == id){
                    encontrado = 1;
                    switch (opcao){
                        case 1: strcpy(e.cliente, novo_texto); break;
                        case 2: strcpy(e.origem, novo_texto);  break;
                        case 3: strcpy(e.destino, novo_texto); break;
                        case 4: e.peso = novo_peso;            break;
                    }
                }
                fprintf(troca, "%d;%s;%s;%s;%.1f;%s\n", e.id, e.cliente, e.origem, e.destino, e.peso, e.status);
            }

            fclose(entregatr);
            fclose(troca);

            if(encontrado){
                remove(ARQUIVO_ENTREGASTR);
                rename(ARQUIVO_TROCA, ARQUIVO_ENTREGASTR);
                printf("Entrega #%d atualizada com sucesso!\n", id);
            } else {
                remove(ARQUIVO_TROCA);
                printf("Nenhuma entrega encontrada com o ID %d.\n", id);
            }
            break;
        }

        case 3:{
            Entrega e;
            char nome[MAX_NOME];
            char pasta[LINHA];
            char caminho[LINHA];
            char datas[100][MAX_NOME]; // datas das rotas em andamento (nome do arquivo sem o .csv)
            char destino_rota[MAX_NOME];
            int id;
            int total_rotas = 0;
            int escolha = 0;
            DIR *dir;
            struct dirent *item;

            listar(1);
            printf("Digite o ID do motorista que você quer atualizar a rota\n");
            if(scanf(" %d", &id) != 1){
                limpar_buffer();
                id = 0;
            }

            strcpy(nome, relacionar_id_motorista(id));
            snprintf(pasta, sizeof(pasta), "%s/%s", PASTA_ROTAS, nome);

            if(nome[0] == '\0'){
                printf("Nenhum motorista encontrado com o ID %d.\n", id);
            }
            else if((dir = opendir(pasta)) == NULL){
                printf("O motorista %s ainda não possui rotas.\n", nome);
            }
            else{
                // Lista somente as rotas em andamento (com alguma encomenda EM ROTA)
                printf("\nRotas em andamento de %s:\n", nome);
                while((item = readdir(dir)) != NULL && total_rotas < 100){
                    size_t tam = strlen((*item).d_name);
                    int qtd_em_rota = 0;
                    FILE *rota;

                    if(tam < 5 || strcmp((*item).d_name + tam - 4, ".csv") != 0)
                        continue; // só interessam os arquivos de rota (.csv)

                    snprintf(caminho, sizeof(caminho), "%s/%s", pasta, (*item).d_name);
                    rota = fopen(caminho, "r");
                    if(rota == NULL)
                        continue;

                    destino_rota[0] = '\0';
                    fgets(linha, sizeof(linha), rota); // pula o cabeçalho
                    while(fgets(linha, sizeof(linha), rota) != NULL){
                        if(sscanf(linha, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6){
                            if(destino_rota[0] == '\0')
                                strcpy(destino_rota, e.destino);
                            if(strcmp(e.status, Status_encomenda[1]) == 0)
                                qtd_em_rota++;
                        }
                    }
                    fclose(rota);

                    if(qtd_em_rota > 0){
                        snprintf(datas[total_rotas], MAX_NOME, "%.*s", (int)(tam - 4), (*item).d_name); //primeira volta total_rotas = 0
                        total_rotas++;
                        printf("%d - Rota %s | Destino: %s | %d encomenda(s) em rota\n", total_rotas, datas[total_rotas - 1], destino_rota, qtd_em_rota);
                    }
                }
                closedir(dir);

                if(total_rotas == 0){
                    printf("O motorista %s não possui rotas em andamento.\n", nome);
                }
                else{
                    do{
                        printf("Digite o número da rota que deseja atualizar (0 para cancelar): ");
                        if(scanf(" %d", &escolha) != 1){
                            limpar_buffer();
                            escolha = -1;
                        }
                    }while(escolha < 0 || escolha > total_rotas);

                    if(escolha != 0){
                        int rota_escolhida = escolha - 1;
                        int faltam = 0;      // encomendas EM ROTA no início da atualização
                        int atual = 0;       // encomenda que está sendo mostrada agora
                        int atualizados = 0; // encomendas que tiveram o status alterado
                        int parar = 0;       // 1 = o usuário quis parar antes de acabar
                        int n_final = 0, n_entregue = 0, n_devolvida = 0, n_insucesso = 0;
                        FILE *arq_rota;
                        FILE *troca;

                        snprintf(caminho, sizeof(caminho), "%s/%s.csv", pasta, datas[rota_escolhida]);
                        arq_rota = fopen(caminho, "r");
                        troca = fopen(ARQUIVO_TROCA, "w");

                        if(arq_rota == NULL || troca == NULL){
                            printf("Não foi possível abrir os arquivos da rota!\n");
                            if(arq_rota != NULL) fclose(arq_rota);
                            if(troca != NULL){
                                fclose(troca);
                                remove(ARQUIVO_TROCA);
                            }
                        }
                        else{
                            // Conta quantas encomendas ainda estão EM ROTA
                            fgets(linha, sizeof(linha), arq_rota); // pula o cabeçalho
                            while(fgets(linha, sizeof(linha), arq_rota) != NULL){
                                if(sscanf(linha, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6
                                   && strcmp(e.status, Status_encomenda[1]) == 0){
                                    faltam++;
                                }
                            }

                            // Volta ao início e copia tudo para o arquivo de troca, perguntando o status de cada encomenda EM ROTA
                            rewind(arq_rota);
                            fgets(linha, sizeof(linha), arq_rota); // lê o cabeçalho
                            fputs(linha, troca);                   // e copia para o arquivo de troca

                            while(fgets(linha, sizeof(linha), arq_rota) != NULL){
                                if(sscanf(linha, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) != 6){
                                    fputs(linha, troca); // não é encomenda (linha do frete): mantém como está
                                    continue;
                                }

                                if(!parar && strcmp(e.status, Status_encomenda[1]) == 0){
                                    atual++;
                                    limpar_tela();
                                    printf("Encomenda %d de %d (faltam %d após esta)\n", atual, faltam, faltam - atual);
                                    printf("\n========================================\n");
                                    printf(" ENTREGA #%d\n", e.id);
                                    printf("----------------------------------------\n");
                                    printf(" Cliente : %s\n", e.cliente);
                                    printf(" Origem  : %s\n", e.origem);
                                    printf(" Destino : %s\n", e.destino);
                                    printf(" Peso    : %.1f kg\n", e.peso);
                                    printf(" Status  : %s\n", e.status);
                                    printf("========================================\n");
                                    do{
                                        printf("Qual o novo status desta encomenda?\n"
                                               "1 - %s\n"
                                               "2 - %s\n"
                                               "3 - %s\n"
                                               "0 - Parar por aqui (as demais continuam EM ROTA)\n",
                                               Status_encomenda[2], Status_encomenda[3], Status_encomenda[4]);
                                        if(scanf(" %d", &escolha) != 1){
                                            limpar_buffer();
                                            escolha = -1;
                                        }
                                        if(escolha < 0 || escolha > 3){
                                            printf("Digite uma opção válida!\n");
                                        }
                                    }while(escolha < 0 || escolha > 3);

                                    if(escolha == 0){
                                        parar = 1;
                                    } else {
                                        strcpy(e.status, Status_encomenda[escolha + 1]); // 1 = ENTREGUE, 2 = DEVOLVIDA, 3 = INSUCESSO
                                        atualizados++;
                                    }
                                }

                                // Conta todas as encomendas com status diferente de EM ROTA (base da produtividade)
                                if(strcmp(e.status, Status_encomenda[1]) != 0){
                                    n_final++;
                                    if(strcmp(e.status, Status_encomenda[2]) == 0) n_entregue++;
                                    else if(strcmp(e.status, Status_encomenda[3]) == 0) n_devolvida++;
                                    else if(strcmp(e.status, Status_encomenda[4]) == 0) n_insucesso++;
                                }
                                fprintf(troca, "%d;%s;%s;%s;%.1f;%s\n", e.id, e.cliente, e.origem, e.destino, e.peso, e.status);
                            }

                            fclose(arq_rota);
                            fclose(troca);

                            limpar_tela();
                            if(atualizados == 0){
                                remove(ARQUIVO_TROCA);
                                printf("Nenhuma encomenda foi atualizada.\n");
                            }
                            else{
                                FILE *prod;

                                remove(caminho);
                                rename(ARQUIVO_TROCA, caminho);
                                printf("Rota %s atualizada com sucesso!\n", datas[rota_escolhida]);
                                if(faltam - atualizados > 0)
                                    printf("Ainda restam %d encomenda(s) em rota.\n", faltam - atualizados);
                                else
                                    printf("Rota concluída!\n");

                                // Produtividade: garante a pasta raiz de produtividade (a do motorista é criada por acessar_pasta)
                                if(_mkdir(PASTA_PRODUTIVIDADE) != 0 && errno != EEXIST){
                                    perror(PASTA_PRODUTIVIDADE);
                                }

                                // O relatório é escrito primeiro no arquivo multiuso e depois movido por acessar_pasta(2, ...)
                                // para produtividade/<motorista>/<data da rota>.txt
                                prod = fopen(ARQUIVO_MULTIUSO, "w");
                                if(prod == NULL){
                                    perror(ARQUIVO_MULTIUSO);
                                }
                                else{
                                    fprintf(prod, "Motorista: %s\n", nome);
                                    fprintf(prod, "Rota: %s\n", datas[rota_escolhida]);
                                    fprintf(prod, "Encomendas finalizadas: %d\n", n_final);
                                    fprintf(prod, "Entregues  : %.1f%% (%d de %d)\n", 100.0 * n_entregue / n_final, n_entregue, n_final);
                                    fprintf(prod, "Devolvidas : %.1f%% (%d de %d)\n", 100.0 * n_devolvida / n_final, n_devolvida, n_final);
                                    fprintf(prod, "Insucessos : %.1f%% (%d de %d)\n", 100.0 * n_insucesso / n_final, n_insucesso, n_final);
                                    fclose(prod);

                                    acessar_pasta(2, nome, datas[rota_escolhida]);
                                    printf("Produtividade salva em '%s/%s/%s.txt'.\n", PASTA_PRODUTIVIDADE, nome, datas[rota_escolhida]);
                                }
                            }
                        }
                    }
                }
            }
            sleep(3);
            limpar_tela();
            break;
        }









    }
}


/**
 * @brief Função de excluir global
 *
 * A função funcionará por tipos, onde, 1 = Motorista, 2 = Encomenda
 * Motorista: só sai do arquivo de motoristas, e só se estiver SUSPENSO e sem rotas em andamento.
 * As pastas de rotas e de produtividade dele nunca são apagadas (histórico da empresa).
 * Encomenda: só é excluída do arquivo de triagem de entregas.
 */
void excluir(int objeto){
    char linha[LINHA];
    char confirmacao = 'n';
    switch (objeto)
    {
        case 1:{
            Motorista m;
            Entrega e;
            char pasta[LINHA];
            char caminho[LINHA];
            int id;
            int encontrado = 0;
            int em_andamento = 0;
            FILE *motorista;
            DIR *dir;
            struct dirent *item;

            listar(1);
            printf("Digite o ID do motorista que você quer excluir\n");
            if(scanf(" %d", &id) != 1){
                limpar_buffer();
                id = 0;
            }

            motorista = fopen(ARQUIVO_MOTORISTA, "r");
            if(motorista == NULL){
                printf("Não foi possível abrir o arquivo de motoristas!\n");
            }
            else{
                // Procura o motorista (a struct 'm' fica preenchida quando ele é encontrado)
                fgets(linha, sizeof(linha), motorista); // pula o cabeçalho
                while (fscanf(motorista, "%d;%79[^;];%14[^;];%14[^;];%f;%14[^\r\n]\n", &m.id, m.nome, m.v.tipo_veiculo, m.v.placa, &m.v.carga_max, m.status) == 6){
                    if(id == m.id){
                        encontrado = 1;
                        break;
                    }
                }
                fclose(motorista);

                if(!encontrado){
                    printf("Nenhum motorista encontrado com o ID %d.\n", id);
                }
                else{
                    // Verifica se alguma rota do motorista ainda tem encomenda EM ROTA
                    snprintf(pasta, sizeof(pasta), "%s/%s", PASTA_ROTAS, m.nome);
                    dir = opendir(pasta);
                    if(dir != NULL){
                        while(!em_andamento && (item = readdir(dir)) != NULL){
                            size_t tam = strlen((*item).d_name); //variável sem sinal = unsigned
                            FILE *rota;

                            if(tam < 5 || strcmp((*item).d_name + tam - 4, ".csv") != 0)
                                continue;

                            snprintf(caminho, sizeof(caminho), "%s/%s", pasta, (*item).d_name);
                            rota = fopen(caminho, "r");
                            if(rota == NULL)
                                continue;

                            fgets(linha, sizeof(linha), rota); // pula o cabeçalho
                            while(!em_andamento && fgets(linha, sizeof(linha), rota) != NULL){
                                if(sscanf(linha, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6
                                   && strcmp(e.status, Status_encomenda[1]) == 0){
                                    em_andamento = 1;
                                }
                            }
                            fclose(rota);
                        }
                        closedir(dir);
                    }
                    
                    //RN
                    if(em_andamento){
                        printf("O motorista %s possui rota(s) em andamento e não pode ser excluído.\n", m.nome);
                    }
                    else if(strcmp(m.status, Status[2]) != 0){
                        printf("Só é possível excluir motoristas com status %s (status atual: %s).\n"
                               "Atualize o status do motorista antes de excluir.\n", Status[2], m.status);
                    }
                    else{
                        printf("Tem certeza que deseja excluir o motorista %s (ID %d)? (s/n): ", m.nome, m.id);
                        scanf(" %c", &confirmacao);

                        if(confirmacao == 's' || confirmacao == 'S'){
                            FILE *troca = fopen(ARQUIVO_TROCA, "w");
                            motorista = fopen(ARQUIVO_MOTORISTA, "r");

                            if(motorista == NULL || troca == NULL){
                                printf("Não foi possível abrir os arquivos do motorista!\n");
                                if(motorista != NULL) fclose(motorista);
                                if(troca != NULL){
                                    fclose(troca);
                                    remove(ARQUIVO_TROCA);
                                }
                            }
                            else{
                                // Copia tudo para o arquivo de troca, menos o motorista excluído
                                fgets(linha, sizeof(linha), motorista); // lê o cabeçalho
                                fputs(linha, troca);                    // e copia para o arquivo de troca
                                while (fscanf(motorista, "%d;%79[^;];%14[^;];%14[^;];%f;%14[^\r\n]\n", &m.id, m.nome, m.v.tipo_veiculo, m.v.placa, &m.v.carga_max, m.status) == 6){
                                    if(m.id != id){
                                        fprintf(troca, "%d;%s;%s;%s;%.1f;%s\n", m.id, m.nome, m.v.tipo_veiculo, m.v.placa, m.v.carga_max, m.status);
                                    }
                                }
                                fclose(motorista);
                                fclose(troca);

                                remove(ARQUIVO_MOTORISTA);
                                rename(ARQUIVO_TROCA, ARQUIVO_MOTORISTA);
                                printf("Motorista #%d excluído do cadastro.\n"
                                       "As pastas de rotas e de produtividade dele foram mantidas como histórico.\n", id);
                            }
                        }
                        else{
                            printf("Exclusão cancelada.\n");
                        }
                    }
                }
            }
            sleep(3);
            limpar_tela();
            break;
        }

        case 2:{
            Entrega e;
            int id;
            int encontrado = 0;
            FILE *entregatr;
            FILE *troca;

            listar(2);
            printf("Digite o ID da encomenda que você quer excluir\n");
            if(scanf(" %d", &id) != 1){
                limpar_buffer();
                id = 0;
            }

            entregatr = fopen(ARQUIVO_ENTREGASTR, "r");
            if(entregatr == NULL){
                printf("Não foi possível abrir o arquivo '%s'\n", ARQUIVO_ENTREGASTR);
            }
            else{
                // Procura a encomenda e mostra os dados dela
                fgets(linha, sizeof(linha), entregatr); // pula o cabeçalho
                while (fscanf(entregatr, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]\n", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6){
                    if(id == e.id){
                        encontrado = 1;
                        break;
                    }
                }

                if(!encontrado){
                    fclose(entregatr);
                    printf("Nenhuma encomenda encontrada com o ID %d.\n", id);
                }
                else{
                    printf("\n========================================\n");
                    printf(" ENTREGA #%d\n", e.id);
                    printf("----------------------------------------\n");
                    printf(" Cliente : %s\n", e.cliente);
                    printf(" Origem  : %s\n", e.origem);
                    printf(" Destino : %s\n", e.destino);
                    printf(" Peso    : %.1f kg\n", e.peso);
                    printf(" Status  : %s\n", e.status);
                    printf("========================================\n");
                    printf("Tem certeza que deseja excluir esta encomenda? (s/n): ");
                    scanf(" %c", &confirmacao);

                    troca = NULL;
                    if(confirmacao == 's' || confirmacao == 'S'){
                        troca = fopen(ARQUIVO_TROCA, "w");
                    }

                    if(troca == NULL){
                        fclose(entregatr);
                        if(confirmacao == 's' || confirmacao == 'S')
                            printf("Não foi possível abrir o arquivo de troca!\n");
                        else
                            printf("Exclusão cancelada.\n");
                    }
                    else{
                        // Volta ao início e copia tudo para o arquivo de troca, menos a encomenda excluída
                        rewind(entregatr);
                        fgets(linha, sizeof(linha), entregatr); // lê o cabeçalho
                        fputs(linha, troca);                    // e copia para o arquivo de troca
                        while (fscanf(entregatr, "%d;%79[^;];%79[^;];%79[^;];%f;%14[^\r\n]\n", &e.id, e.cliente, e.origem, e.destino, &e.peso, e.status) == 6){
                            if(e.id != id){
                                fprintf(troca, "%d;%s;%s;%s;%.1f;%s\n", e.id, e.cliente, e.origem, e.destino, e.peso, e.status);
                            }
                        }
                        fclose(entregatr);
                        fclose(troca);

                        remove(ARQUIVO_ENTREGASTR);
                        rename(ARQUIVO_TROCA, ARQUIVO_ENTREGASTR);
                        printf("Encomenda #%d excluída do arquivo de triagem.\n", id);
                    }
                }
            }
            sleep(3);
            limpar_tela();
            break;
        }
    }
}
