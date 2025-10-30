#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

typedef struct Node{
  int frequency;
  int ascii_code;
  char *huff_code;
  struct Node *left;
  struct Node *right;
} Node;

const char *ascii32[] = {
    "NUL", "SOH", "STX", "ETX", "EOT", "ENQ", "ACK", "BEL",
    "BS", "HT", "LF", "VT", "FF", "CR", "SO", "SI",
    "DLE", "DC1", "DC2", "DC3", "DC4", "NAK", "SYN", "ETB",
    "CAN", "EM", "SUB", "ESC", "FS", "GS", "RS", "US", "SP"
};

int compare_frequency(const void *a, const void *b)
{
  const Node *n1 = *(const Node **)a;
  const Node *n2 = *(const Node **)b;

  // return smaller value
  return n1->frequency - n2->frequency;
}

void debug_output(int frequency_table[256][2], Node *frequencies[256], char *huff_codes[256], int node_count)
{
  printf("Debug Mode Active\n");
  printf("(Debug) Frequency Table of Ascii codes: \n");
  for (int i = 0; i < 256; i++)
  {
    if (i < 33)
      printf("%s: %d\n", ascii32[i], frequency_table[i][1]);
    else
      printf("%c: %d\n", i, frequency_table[i][1]);
  }
  
  printf("(Debug) Sorted frequencies: \n");
  for (int i = 0; i < node_count; i++)
  {
    if (frequencies[i]->frequency == 0)
      continue;
    if (frequencies[i]->ascii_code < 33)
      printf("%s: %d\n", ascii32[frequencies[i]->ascii_code], frequencies[i]->frequency);
    else
      printf("%c: %d\n", frequencies[i]->ascii_code, frequencies[i]->frequency);
  }

  printf("(Debug) Huffman Codes:\n");
    for (int i = 0; i < 256; i++)
    {
        if (huff_codes[i] != NULL)
        {
	  if (i < 33)
	    printf("%-3s : %s\n", ascii32[i], huff_codes[i]);
          else
	    printf("%c   : %s\n", i, huff_codes[i]);
        }
    }
}

Node *create_node(int frequency, int ascii_code, Node *left, Node *right)
{
  Node *node = malloc(sizeof(Node));
  node->frequency = frequency;
  node->ascii_code = ascii_code;
  node->left = left;
  node->right = right;

  return node;
}

Node *huffman_tree(Node *nodes[], int count)
{
  while(count > 1)
  {
    // Combine the lower frequency nodes                                                                                                        
    Node *left = nodes[0];
    Node *right = nodes[1];

    Node *combined = create_node(left->frequency + right->frequency, -1, left, right);

    // Shift list back, reset lowest frequency                                                                                                  
    for (int i = 2; i < count; i++)
    {
      nodes[i - 2] = nodes[i];
    }

    // Add new node to the end                                                                                                                  
    nodes[count - 2] = combined;

    count--;

    qsort(nodes, count, sizeof(Node *), compare_frequency);
  }

  return nodes[0]; //root node                                                                                                                  
}
                                                              
void generate_codes(Node *root, char *path, int depth, char *codes[256])
{
  // base case                                                                                                                                   
  if (!root)
    return;

  // leaf node
  if (!root->left && !root->right)
  {
    path[depth] = '\0';
    root->huff_code = strdup(path);
    codes[root->ascii_code] = root->huff_code;
    return;
  }

  path[depth] = '0';
  generate_codes(root->left, path, depth + 1, codes);

  path[depth] = '1';
  generate_codes(root->right, path, depth + 1, codes);
}

void write_file(char *input_file, char *output_file, char *huff_codes[256])
{
  FILE *in = fopen(input_file, "r");
  FILE *out = fopen(output_file, "wb");

  unsigned char buffer = 0;
  int bit_counter = 0;
  int ch;

  while ((ch = fgetc(in)) != EOF)
  {
    char *code = huff_codes[ch];

    for (int i = 0; code[i] != '\0'; i++)
    {
      buffer <<= 1;
      if (code[i] == '1') buffer |= 1;
      bit_counter++;

      if (bit_counter == 8)
      {
        fwrite(&buffer, 1, 1, out);
        buffer = 0;
        bit_counter = 0;
      }
    }
  }

  if (bit_counter > 0)
  {
    buffer <<= (8 - bit_counter);
    fwrite(&buffer, 1, 1, out);
  }

  fclose(in);
  fclose(out);
}

void file_manager(char *input_file, char *output_file, int debug_mode)
{
  int frequency_table[256][2] = {0};
  
  FILE *fp = fopen(input_file, "r");
  int ch;
  while ((ch = fgetc(fp)) != EOF) {
    frequency_table[ch][0] = ch;
    frequency_table[ch][1]++;
  }

  Node *frequencies[256] = {NULL};
  int node_count = 0;
  for (int i = 0; i < 256; i++)
  {
    if (frequency_table[i][1] > 0)
      frequencies[node_count++] = create_node(frequency_table[i][1], frequency_table[i][0], NULL, NULL);
  }
  fclose(fp);

  if (node_count == 0)
  {
    fprintf(stderr, "File inputted has no valid ASCII characters!");
    return;
  }

  qsort(frequencies, node_count, sizeof(frequencies[0]), compare_frequency);
  Node *root = huffman_tree(frequencies, node_count);

  char *huff_codes[256] = {NULL};
  char traverse_path[256];
  generate_codes(root, traverse_path, 0, huff_codes);

  if (debug_mode == 1)
    debug_output(frequency_table, frequencies, huff_codes, node_count);
  
  write_file(input_file, output_file, huff_codes);
}

int main(int argc, char **argv)
{
  // Default values
  char *filename_i = "completeShakespeare.txt";
  char *output_i = "huffshake.out";
  int debug_mode = 0;
  
  int code;
  while((code = getopt(argc, argv, "i:o:d")) != -1) {
    switch (code) 
    {
        case 'i': filename_i = optarg; break;
        case 'o': output_i = optarg; break;
        case 'd': debug_mode = 1; break;
        default:
    }
  }

  file_manager(filename_i, output_i, debug_mode);
  
  return 0;
}
