#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "GPS.H"

void limparBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

int main() {
    Grafo *gps = criarGrafo(32);
    if (gps == NULL) {
        printf("Erro critico ao inicializar o sistema!\n");
        return 1;
    }

    carregarDados(gps, ARQUIVO_DADOS);
    for (int i = 0; i < gps->numCidades; i++) {
        char *sep = strchr(gps->cidades[i].nome, ';');
        if (sep != NULL) {
            *sep = '\0';
        }
    }

    int opcao, origem, destino, idCriado;
    float distancia;
    char nome[TAM_NOME];

    do {
        printf("\nSISTEMA DE CAMINHOS MINIMOS\n");
        printf("1  - Cadastrar cidade\n");
        printf("2  - Remover cidade\n");
        printf("3  - Cadastrar estrada via dupla (peso > 0)\n");
        printf("4  - Cadastrar conexao direcionada (origem -> destino, aceita negativo)\n");
        printf("5  - Listar cidades e conexoes\n");
        printf("6  - Calcular menor caminho (Dijkstra)\n");
        printf("7  - Calcular menor caminho (Bellman-Ford / ciclo negativo)\n");
        printf("8  - Comparar Dijkstra x Bellman-Ford\n");
        printf("9  - Percorrer rede em largura (BFS)\n");
        printf("10 - Percorrer rede em profundidade (DFS)\n");
        printf("11 - Salvar dados em arquivo\n");
        printf("12 - Carregar dados (capitais ou digite 364 para todas as cidades)\n");
        printf("0  - Sair\n");
        printf("Escolha uma opcao: ");

        if (scanf("%d", &opcao) != 1) {
            limparBuffer();
            opcao = -1;
        } else {
            limparBuffer();
        }

        switch (opcao) {
            case 1:
                printf("Digite o nome da cidade: ");
                if (fgets(nome, sizeof(nome), stdin) != NULL) {
                    nome[strcspn(nome, "\n")] = '\0';
                    idCriado = cadastrarCidade(gps, nome);
                    if (idCriado != -1) {
                        printf("Cidade '%s' cadastrada com ID [%d].\n", nome, idCriado);
                    }
                }
                break;

            case 2: {
                if (gps->numCidades == 0) {
                    printf("Nenhuma cidade cadastrada para remover!\n");
                    break;
                }
                int tipoRemocao = 0;
                printf("Remover por [1] ID ou [2] Nome? ");
                if (scanf("%d", &tipoRemocao) != 1) {
                    limparBuffer();
                    printf("Opcao de remocao invalida!\n");
                    break;
                }
                limparBuffer();

                if (tipoRemocao == 1) {
                    listarCidades(gps);
                    int idRemover = -1;
                    printf("Digite o ID da cidade a remover: ");
                    if (scanf("%d", &idRemover) == 1) {
                        limparBuffer();
                        removerCidade(gps, idRemover, 1);
                    } else {
                        limparBuffer();
                        printf("ID invalido!\n");
                    }
                } else if (tipoRemocao == 2) {
                    printf("Digite o nome da cidade a remover: ");
                    if (fgets(nome, sizeof(nome), stdin) != NULL) {
                        nome[strcspn(nome, "\n")] = '\0';
                        removerCidadePorNome(gps, nome, 1);
                    }
                } else {
                    printf("Opcao de remocao invalida!\n");
                }
                break;
            }

            case 3:
                if (gps->numCidades < 2) {
                    printf("Cadastre pelo menos 2 cidades antes de criar estradas!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade de origem: ");
                scanf("%d", &origem);
                printf("Digite o ID da cidade de destino: ");
                scanf("%d", &destino);
                printf("Digite a distancia (km): ");
                scanf("%f", &distancia);
                limparBuffer();
                cadastrarEstrada(gps, origem, destino, distancia, 1);
                break;

            case 4:
                if (gps->numCidades < 2) {
                    printf("Cadastre pelo menos 2 cidades antes de criar conexoes!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade de origem: ");
                scanf("%d", &origem);
                printf("Digite o ID da cidade de destino: ");
                scanf("%d", &destino);
                printf("Digite o peso (distancia, tempo ou custo - aceita negativo): ");
                scanf("%f", &distancia);
                limparBuffer();
                cadastrarEstradaDirecionada(gps, origem, destino, distancia, 1);
                break;

            case 5:
                listarRede(gps);
                break;

            case 6:
                if (gps->numCidades < 2) {
                    printf("Cadastre pelo menos 2 cidades para calcular rotas!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade de origem: ");
                scanf("%d", &origem);
                printf("Digite o ID da cidade de destino: ");
                scanf("%d", &destino);
                limparBuffer();
                executarDijkstra(gps, origem, destino, 0);
                break;

            case 7:
                if (gps->numCidades < 2) {
                    printf("Cadastre pelo menos 2 cidades para calcular rotas!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade de origem: ");
                scanf("%d", &origem);
                printf("Digite o ID da cidade de destino: ");
                scanf("%d", &destino);
                limparBuffer();
                executarBellmanFord(gps, origem, destino);
                break;

            case 8:
                if (gps->numCidades < 2) {
                    printf("Cadastre pelo menos 2 cidades para comparar!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade de origem: ");
                scanf("%d", &origem);
                printf("Digite o ID da cidade de destino: ");
                scanf("%d", &destino);
                limparBuffer();
                compararAlgoritmos(gps, origem, destino);
                break;

            case 9:
                if (gps->numCidades == 0) {
                    printf("Nenhuma cidade cadastrada!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade inicial para BFS: ");
                scanf("%d", &origem);
                limparBuffer();
                executarBFS(gps, origem);
                break;

            case 10:
                if (gps->numCidades == 0) {
                    printf("Nenhuma cidade cadastrada!\n");
                    break;
                }
                listarCidades(gps);
                printf("Digite o ID da cidade inicial para DFS: ");
                scanf("%d", &origem);
                limparBuffer();
                executarDFS(gps, origem);
                break;

            case 11:
                salvarDados(gps, ARQUIVO_DADOS);
                break;

            case 12: {
                char busca[32];
                printf("Digite '364' para mostrar todas as cidades ou ENTER para capitais: ");
                if (fgets(busca, sizeof(busca), stdin) != NULL) {
                    busca[strcspn(busca, "\n")] = '\0';
                }

                char *arquivoAlvo = (strcmp(busca, "364") == 0) ? "dados_gps_364.txt" : ARQUIVO_DADOS;
                if (carregarDados(gps, arquivoAlvo)) {
                    for (int i = 0; i < gps->numCidades; i++) {
                        char *sep = strchr(gps->cidades[i].nome, ';');
                        if (sep != NULL) {
                            *sep = '\0';
                        }
                    }
                }
                break;
            }

            case 0:
                printf("Encerrando sistema GPS...\n");
                break;

            default:
                printf("Opcao invalida!\n");
                break;
        }
    } while (opcao != 0);

    liberarGrafo(gps);

    return 0;
}
