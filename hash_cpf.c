#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TABLE_SIZE   4999
#define DELETED_MARK "DELETED"
#define CPF_LEN      12     /*11 dígitos numéricos + '\0' (ex: "05808629098")*/

typedef struct {
    char cpf[CPF_LEN];
    int  occupied;   /* 0 = vazio, 1 = ocupado, -1 = deletado */
} Slot;

typedef struct {
    Slot  table[TABLE_SIZE];
    int   count;        
    long  collisions;   
} HashTable;


static unsigned int h1(const char *cpf)
{
    unsigned int h = 0;
    while (*cpf)
        h = h * 31 + (unsigned int)(*cpf++ - '0');
    return h % TABLE_SIZE;
}

static unsigned int h2(const char *cpf)
{
    unsigned int h = 0;
    while (*cpf)
        h = h * 37 + (unsigned int)(*cpf++ - '0');
    return 1 + (h % (TABLE_SIZE - 2));
}

HashTable *createHashTable(void)
{
    HashTable *ht = (HashTable *)calloc(1, sizeof(HashTable));
    if (!ht) { perror("calloc"); exit(EXIT_FAILURE); }
    return ht;
}

void freeHashTable(HashTable *ht)
{
    free(ht);
}

/*
 * insertCPF: insere um CPF usando hash duplo.
 * Retorna 1 se inserido, 0 se a tabela está cheia ou CPF já existe.
 * Incrementa ht->collisions a cada sondagem extra necessária.
 */
int insertCPF(HashTable *ht, const char *cpf)
{
    unsigned int idx  = h1(cpf);
    unsigned int step = h2(cpf);
    int first_deleted = -1;

    for (int i = 0; i < TABLE_SIZE; i++)
    {
        Slot *s = &ht->table[idx];

        if (s->occupied == 0)                        
        {
            int dest = (first_deleted >= 0) ? first_deleted : (int)idx;
            strncpy(ht->table[dest].cpf, cpf, CPF_LEN - 1);
            ht->table[dest].cpf[CPF_LEN - 1] = '\0';
            ht->table[dest].occupied = 1;
            ht->count++;
            return 1;
        }

        if (s->occupied == -1)                       
        {
            if (first_deleted < 0) first_deleted = (int)idx;
        }
        else if (strcmp(s->cpf, cpf) == 0)           
        {
            return 0;
        }

        /* colisão: avança pelo passo do hash duplo */
        ht->collisions++;
        idx = (idx + step) % TABLE_SIZE;
    }

    /* tabela cheia — insere na primeira posição deletada se houver */
    if (first_deleted >= 0)
    {
        strncpy(ht->table[first_deleted].cpf, cpf, CPF_LEN - 1);
        ht->table[first_deleted].cpf[CPF_LEN - 1] = '\0';
        ht->table[first_deleted].occupied = 1;
        ht->count++;
        return 1;
    }
    return 0;
}

/*
 * Geração do gráfico (CSV + script gnuplot)  
 * Lê até max_cpfs CPFs do arquivo, inserindo em lotes de 100 e
 * registrando (chaves_inseridas, colisoes_acumuladas) em cada ponto.
 */
void runAndPlot(const char *input_file, int max_cpfs)
{
    HashTable *ht = createHashTable();

    FILE *fin = fopen(input_file, "r");
    if (!fin) { perror("fopen input"); freeHashTable(ht); return; }

    FILE *csv = fopen("colisoes.csv", "w");
    if (!csv) { perror("fopen csv"); fclose(fin); freeHashTable(ht); return; }
    fprintf(csv, "chaves,colisoes\n");

    char cpf[CPF_LEN];
    int  total = 0;
    int  batch = 100;

    while (total < max_cpfs && fscanf(fin, "%11s", cpf) == 1)
    {
        insertCPF(ht, cpf);
        total++;

        if (total % batch == 0 || total == max_cpfs)
            fprintf(csv, "%d,%ld\n", total, ht->collisions);
    }

    fclose(fin);
    fclose(csv);

    printf("[OK] %d chaves inseridas | %ld colisões | fator de carga: %.3f\n",
           ht->count, ht->collisions,
           (double)ht->count / TABLE_SIZE);

    /* Gera script gnuplot automaticamente */
    FILE *gp = fopen("plot_colisoes.gp", "w");
    if (gp)
    {
        fprintf(gp,
            "set terminal pngcairo size 900,500 enhanced font 'Arial,12'\n"
            "set output 'colisoes.png'\n"
            "set title 'Hash Duplo — Chaves Inseridas × Colisões (N=%d)' font ',14'\n"
            "set xlabel 'Chaves Inseridas'\n"
            "set ylabel 'Colisões Acumuladas'\n"
            "set grid\n"
            "set key off\n"
            "plot 'colisoes.csv' using 1:2 with linespoints \\\n"
            "     pt 7 ps 0.6 lc rgb '#1f78b4' lw 2\n",
            TABLE_SIZE);
        fclose(gp);
        printf("[OK] Script gnuplot gerado: plot_colisoes.gp\n");
        printf("     Execute: gnuplot plot_colisoes.gp\n");
    }

    freeHashTable(ht);
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "Uso: %s <arquivo_cpfs.txt> [max_cpfs]\n", argv[0]);
        fprintf(stderr, "  max_cpfs padrão: 4096\n");
        return EXIT_FAILURE;
    }

    int max = (argc >= 3) ? atoi(argv[2]) : 4096;
    if (max <= 0 || max > TABLE_SIZE)
    {
        fprintf(stderr, "max_cpfs deve ser entre 1 e %d\n", TABLE_SIZE);
        return EXIT_FAILURE;
    }

    printf("Tabela hash — tamanho: %d | método: Hash Duplo\n", TABLE_SIZE);
    runAndPlot(argv[1], max);

    return EXIT_SUCCESS;
}