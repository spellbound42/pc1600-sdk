/*
  makePC1600 - turn a .ihx file into a binary image for the SHARP PC-1600

  (c) spellbound
*/


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#else
#include <unistd.h>
#endif


typedef unsigned char BYTE;

#define FILL_BYTE 0xff

int
getnibble (FILE *fin)
{
  int ret;
  int c = getc (fin);

  if (feof (fin) || ferror (fin))
    {
      fprintf (stderr, "error: unexpected end of file.\n");
      exit (6);
    }

  ret = c - '0';
  if (ret > 9)
    {
      ret -= 'A' - '9' - 1;
    }

  if (ret > 0xf)
    {
       ret -= 'a' - 'A';
    }

  if (ret < 0 || ret > 0xf)
    {
      fprintf (stderr, "error: character %02x.\n", ret);
      exit (7);
    }
  return ret;
}

int
getbyte (FILE *fin, int *sum)
{
  int b = (getnibble (fin) << 4) | getnibble (fin);
  *sum += b;
  return b;
}

void
usage (void)
{
  fprintf (stderr,
           "makebin: convert a Intel IHX file to binary or GameBoy format binary.\n"
           "Usage: makebin [options] [<in_file> [<out_file>]]\n"
           "Options:\n"
           "  -s romsize     size of the binary file (default: 65536)\n"
           "  -x address     auto-start address in bank 0, BLOAD runs the program (default: none)\n"
           "Arguments:\n"
           "  <in_file>      optional IHX input file, '-' means stdin. (default: stdin)\n"
           "  <out_file>     optional output file, '-' means stdout. (default: stdout)\n");
}


int
read_ihx (FILE *fin, BYTE *rom, int size, int *real_size, int *real_start)
{
  int record_type;
  *real_start = size;

  do
    {
      int nbytes;
      int addr;
      int checksum, sum = 0;

      if (getc (fin) != ':')
        {
          fprintf (stderr, "error: invalid IHX line.\n");
          return 0;
        }
      nbytes = getbyte (fin, &sum);
      addr = getbyte (fin, &sum) << 8 | getbyte (fin, &sum);
      record_type = getbyte (fin, &sum);
      if (record_type > 1)
        {
          fprintf (stderr, "error: unsupported record type: %02x.\n", record_type);
          return 0;
        }

      if (addr + nbytes > size)
        {
          fprintf (stderr, "error: size of the buffer is too small.\n");
          return 0;
        }

      if (record_type != 1 && addr < *real_start)
        *real_start = addr;
        
      while (nbytes--)
        {
          if (addr < size) {
            rom[addr++] = getbyte (fin, &sum);
          }
        }

      if (addr > *real_size)
        *real_size = addr;

      checksum = getbyte (fin, &sum);
      if (0 != (sum & 0xff))
        {
          fprintf (stderr, "error: bad checksum: %02x.\n", checksum);
          return 0;
        }

      while (isspace (sum = getc (fin)))  /* skip all kind of speces */
        ;
      ungetc (sum, fin);
    }
  while (1 != record_type); /* EOF record */

  return 1;
}

int
main (int argc, char **argv)
{
  int size = 65536, real_size = 0, real_start;
  long exec = -1;                       // auto-start address, -1 = none
  char *end;
  int low, mid, high, rest;
  BYTE *rom;
  FILE *fin, *fout;
  int ret;

#if defined(_WIN32)
  setmode (fileno (stdout), O_BINARY);
#endif

  while (*++argv && '-' == argv[0][0] && '\0' != argv[0][1])
    {
      switch (argv[0][1])
        {
        case 's':
          if (!*++argv)
            {
              usage ();
              return 1;
            }
          size = atoi (*argv);
          break;

        case 'x':
          if (!*++argv)
            {
              usage ();
              return 1;
            }
          exec = strtol (*argv, &end, 0);
          if (*end || exec < 0 || exec >= 0xffff)
            {
              fprintf (stderr, "error: invalid auto-start address %s.\n", *argv);
              return 1;
            }
          break;

        case 'h':
          usage ();
          return 0;

        default:
          usage ();
          return 1;
        }
    }

  fin = stdin;
  fout = stdout;
  if (*argv)
    {
      if ('-' != argv[0][0] || '\0' != argv[0][1])
        {
          if (NULL == (fin = fopen (*argv, "r")))
            {
              fprintf (stderr, "error: can't open %s: ", *argv);
              perror(NULL);
              return 1;
            }
        }
      ++argv;
    }

  if (NULL != argv[0] && NULL != argv[1])
    {
      usage ();
      return 1;
    }

  rom = malloc (size);
  if (rom == NULL)
    {
      fclose (fin);
      fprintf (stderr, "error: couldn't allocate room for the image.\n");
      return 1;
    }
  memset (rom, FILL_BYTE, size);

  real_start = real_size;
  ret = read_ihx (fin, rom, size, &real_size, &real_start);

  fclose (fin);

  if (ret)
    {
      if (*argv)
        {
          if ('-' != argv[0][0] || '\0' != argv[0][1])
            {
              if (NULL == (fout = fopen (*argv, "wb")))
                {
                  fprintf (stderr, "error: can't create %s: ", *argv);
                  perror(NULL);
                  return 1;
                }
            }
        }

      printf("lowest  used address in ihx file: 0x%4x\n", real_start);
      printf("highest used address in ihx file: 0x%4x\n", real_size -1);
      
      real_size = real_size - real_start;
      printf("overall used memory: %d bytes\n", real_size);
                  
      // write constant PC-1600 file header
      fwrite ("\xFF\x10\x00\x00\x10", 1, 5, fout);
      
      // write size (low, mid, high)
      high = real_size / 65536;
      rest = real_size - (high * 65536);
      mid  = rest / 256;
      rest = rest - (mid * 256);
      low  = rest;
 
      fwrite ((BYTE *)&low, 1, 1, fout);
      fwrite ((BYTE *)&mid, 1, 1, fout);
      fwrite ((BYTE *)&high, 1, 1, fout);      
      
      // write load address (low, high, bank) 
      high = real_start / 256;
      low  = real_start - (high * 256);
 
      fwrite ((BYTE *)&low, 1, 1, fout);
      fwrite ((BYTE *)&high, 1, 1, fout);
      fwrite ("\x00", 1, 1, fout);      

      // write auto-start address (low, high, bank), &FFFF and bank &FF = none
      if (exec < 0)
        {
          fwrite ("\xFF\xFF\xFF", 1, 3, fout);
        }
      else
        {
          high = exec / 256;
          low  = exec - (high * 256);
          fwrite ((BYTE *)&low, 1, 1, fout);
          fwrite ((BYTE *)&high, 1, 1, fout);
          fwrite ("\x00", 1, 1, fout);
        }
      
      // write constant header end marker
      fwrite ("\x00\x0F", 1, 2, fout);
      
      // write content
      fwrite (rom + real_start, 1, real_size, fout);
      
      fclose (fout);

      return 0;
    }
  else
    return 1;
}
