// ---------------------------------------------------------------------------
// A utilty to permit automated memoization of functions in C++.  This class
// provides utilities used by the expanded source code.  Most of this file
// contains utilities to support the hashing functions for the cache.  There
// is no standard hash table library for C++, so I wrote my own.  At the end
// of the file is code that should permit writing caches to disk and reading
// them in again.
//
// For technical details on the tool, see:
//    Paul McNamee and Marty Hall, "Developing a Tool for Memoizing Functions
//                                  in C++", ACM SIGPLAN Notices, August 1998  
//   
//  3/96 Paul McNamee (c) 1996, 1997, 1998
// ---------------------------------------------------------------------------

#include "Memo-Fn.h"

inline float square (float x) { return x * x; }

// ---------------------------------------------------------------------------
// My testing showed that my handwritten version of memeql was faster than
// using memcmp.  Speed is especially important here because we want to keep
// the overhead low, and this function is called for any retrieval from the
// cache

inline unsigned int even_memeql (char *a, char *b, size_t n) {
   for(; n; a+= sizeof(unsigned long int), b+= sizeof(unsigned long int), --n)
      if ((* (unsigned long int *) a) != (* (unsigned long int *) b)) return 0;
   return 1;

}

inline unsigned int odd_memeql (char *a, char *b, size_t n) {
   for(; n; ++a, ++b, --n)
      if (*a != *b) return 0;
   return 1;
}

// ---------------------------------------------------------------------------
// For this application memeql is 5-10% faster than calling (!memcmp).

inline unsigned int memeql (const char *s1, const char *s2, size_t n) {
   char *a = (char *) s1;
   char *b = (char *) s2;
   if (even_memeql(a, b, (n / sizeof(unsigned long int))) &&
       odd_memeql(a, b, (n % sizeof(unsigned long int))) )
      return 1;
   return 0;
}

// ------------------------------------------------------------------------ */
// Updates a tree of (function-name --> Memo_Fn object) and sets
// instance variables.

Memo_Fn::Memo_Fn (char *name, unsigned short nargs, size_t *argsizes, unsigned short vsize)
	: _left(NULL), _right(NULL), _threshold(4.0F), _resize_ratio(2.0F), _M(DEFAULT_TABLE_SIZE),
	_N(0), _num_calls(0), _nargs(nargs), _argsizes(argsizes), _valsize(vsize), _on(1)
{
	int size = 0;
      for(int i=0; i<nargs; i++)
         size += argsizes[i];
      _argsize = size;
      _fname = new char[strlen(name)];
      strcpy(_fname, name);
      // Ugly syntax.  An array of _M pointers to Memo_Node, cf, ARM, pg 62
      _table = new (Memo_Node (* [_M]));
      for(i=0; i<_M; i++)
         _table[i] = NULL;
      if (strcmp(name, "Functions"))
         Functions->Insert(this);
}

Memo_Fn::~Memo_Fn ()  {
  Clrhash();  // Clear the cache!
  delete [] _table;
  delete [] _fname;
}

// // ---------------------------------------------------------------------------
// // Hybrid Hash function has stddev == 1.09
// // Was a Bad hash function.  Hash(1234) == Hash(2341) == (Hash 4321) == ....
// unsigned int Memo_Fn::Hash (const char *s) {
//   static double A = 0.6180340051651001F;
//   double x = 0.0F;
//   unsigned int hashval = 0;
//   unsigned short i;
//   for(i=0; i<_argsize; i++) {
//      x += (A * s[i]);
//      hashval = s[i] + 31 * hashval;
//   }
//   // Old Way gets remainder, explicitly.  But I dont really need it.
//   // return (unsigned int) (_M * modf(x, &dummy));
//   return ((unsigned int) (_M * ((x - floor(x)) / 2.0F))) + (hashval % (_M / 2));
//   // std== 5.07  return ((unsigned int) (_M * ((x - floor(x)))));
// }

// std for Division alone was 1.81
unsigned int Memo_Fn::Hash (const char *s) {
   unsigned int hashval, i;
   for(hashval=0, i=0; i<_argsize; i++)
      hashval = s[i] + 31 * hashval;
   return hashval % _M;
}


// ---------------------------------------------------------------------------
// Memeql is believed to be 5-10% faster than the system memcmp for this
// application (numbers based on Solaris 2.4)

Memo_Node *Memo_Fn::Gethash (char *key) {
  Memo_Node *np;
  _num_calls++;
  for(np=_table[Hash(key)]; np; np=np->next) {
    if (memeql(key, np->key, _argsize)) {
      return np;
    }
  }
  return NULL;
}

// ---------------------------------------------------------------------------
// Note that since for memoization, Puthashing is always preceded by a
// failed Gethash, I could make Puthash more efficient by storing the
// failed pointer address instead of calling Hash again.  Also, Since
// I'm really assuming we'll never overwrite data, I don't need to
// bother with the check to see if the table is occupied.

Memo_Node *Memo_Fn::Puthash(char *key, char *value) {
  if (((float) _N / (float) _M) > _threshold) {
    Rehash();
  }
  _N++;
  unsigned int hashval;
  Memo_Node *np;
  np = new Memo_Node;
  np->key = key;
  hashval = Hash(key);
  np->next = (_table)[hashval];
  (_table)[hashval] = np;
  np->value = new char [_valsize];
  memcpy(np->value, value, _valsize);
  /* For memoization, we will probably never ovewrrite an existing value in the table.
     If we might, we'd need to free the old value, allocate the new value, and
     assign. */
  Memo_Node *par = np, *tmp;
  while (par->next) {
    tmp = par->next;
      if (memeql(key, tmp->key, _argsize)) { // Delete record
        delete [] tmp->value;
        delete [] tmp->key;
        par->next = tmp->next;
        delete tmp;
        break;
    }
    par = par->next; 
  }
  return np;
}

// ---------------------------------------------------------------------------
// Sethash only finds a cell and assigns a value, it is simpler than puthash.
//  (and it is used by rehash for efficiency)

void Memo_Fn::Sethash(const char *key, const char *value) {
  unsigned int index = Hash(key);
  Memo_Node *np = new Memo_Node;
  np->next = _table[index];
  _table[index] = np;
  np->key = (char *) key;
  np->value = (char *) value;
}  

// ---------------------------------------------------------------------------
// Since I'm back to using the division hash function, I should work to make
// _M prime.

void Memo_Fn::Rehash () {
  unsigned int oldsize = _M, i;
  _M = (unsigned int) floor(_resize_ratio * _M);
  // Ugly syntax.  An array of _M pointers to Memo_Node, cf, ARM, pg 62
  Memo_Node **largertable = new (Memo_Node (* [_M])) ;
  for(i=0; i<_M; i++)
     largertable[i] = NULL;
  Memo_Node **oldtable = _table;

  _table = largertable; 
  for(i=0; i<oldsize; i++) {
    Memo_Node *np = oldtable[i];
    while (np != NULL) {
      Sethash(np->key, np->value);
      np->key = NULL;  
      np->value = NULL;
      np = np->next;
    }
  }
  delete [] oldtable;
}

void Memo_Fn::Clrhash (int size) {
  for(int i=0; i<_M; i++)
     if (_table[i] != NULL) delete _table[i];
  delete [] _table;
  _M = size;
  _table = new (Memo_Node (* [_M]));
  for(i=0; i<_M; i++)
     _table[i] = NULL;
  _N = 0;
  _num_calls = 0;
}

// ---------------------------------------------------------------------------
// mean computes the average expected length of a linked list (chain) in the
// hash table assumming a random distribution.  stddev calculates the standard
// deviation of the length of the linked lists in the hash table.

inline float Memo_Fn::mean () const {
  return ((float) _N) / ((float) _M);
}

inline float Memo_Fn::stddev () const {
  float sumsqdiff(0);
  float avg = mean();
  Memo_Node *np;
  int len;
  if (!_N) return 0.0F;
  for(int i=0; i<_M; i++) {
    np = _table[i];
    len=0;
    while (np != NULL) {
      len++;
      np = np->next;
    }
    sumsqdiff += square(len - avg);
  }
  sumsqdiff /= ((float) _N);
  return sqrt(sumsqdiff);
}


// ---------------------------------------------------------------------------
// Global Data:

size_t memo_root_arglist[] = {0};
Memo_Fn * Memo_Fn::Functions = new Memo_Fn("Functions", 1, memo_root_arglist, 0);

// ---------------------------------------------------------------------------
// Insert a new Memo_Fn object into the tree (only done once for a newly
// memoized function)

void Memo_Fn::Insert (Memo_Fn *mf) {
  if (strcmp(mf->GetName(), GetName()) < 0) // less than
     if (_left)
        _left->Insert(mf);
     else
        _left = mf;
  else
     if (_right)
        _right->Insert(mf);
     else
        _right = mf;
}

// Find the Memo_Fn object for this function name
Memo_Fn *Memo_Fn::Find (const char *name) {
   int sign = strcmp(name, GetName());
   if (!sign)
      return this;
   else
      if (sign < 0)
         return _left->Find(name);
      else
         return _right->Find(name);
}

// Turn memoization on for the specified function
void Memo_Fn::On (const char *fn) {
  Memo_Fn *mf = Memo_Fn::Functions->Find(fn);
  if (mf) mf->_on = 1;
}

// Turn memoization off for the specified function
void Memo_Fn::Off (const char *fn) {
  Memo_Fn *mf = Memo_Fn::Functions->Find(fn);
  if (mf) mf->_on = 0;
}

// Clear the cache of the specified function
void Memo_Fn::Clear_Table (const char *fn) {
  Memo_Fn *mf = Memo_Fn::Functions->Find(fn);
  if (mf) {
    mf->Clrhash();
  }
}

// Print interesting information about the memoized function
void Memo_Fn::Print_Summary (const char *fn) {
  Memo_Fn *mf = Memo_Fn::Functions->Find(fn);
  if (mf) {
    printf("Function %s is %s using memoization:\n", fn, ((mf->On_p()) ? "" : "not"));
    printf("\tNumber of Calls:            %d\n", mf->_num_calls);
    printf("\tNumber of Stored Values:    %d\n", mf->_N);
    printf("\tArgsize is:                 %d\n", mf->_argsize);
    if (mf->_num_calls == 0)
      printf("\t%% calls to actual:          NA\n\n");
    else
      printf("\t%% calls to actual:          %.2f\n\n", (((float) mf->_N) / ((float) mf->_num_calls)) * 100.0F);
    printf("\tTable Size:                 %d\n", mf->_M);
    printf("\tLoad Factor (N/M):          %.2f\n", ((float) mf->_N) / ((float) mf->_M));
    printf("\tChain Length stddev:        %.3f\n\n", mf->stddev());
    printf("Memory Consumed (bytes):      %ld\n", (mf->_M * (sizeof(Memo_Node))) +
                                                  (mf->_N * (mf->_argsize + mf->_valsize)));
  }
}


// ---------------------------------------------------------------------------
// Utility to store data to disk and retrieve it.  The data file has a header
// (3 ints, keysize, valsize, num-entries) before the data.  The file is binary.
// ---------------------------------------------------------------------------

void Memo_Fn::Restore_Table (const char *fn) {
  unsigned int header[3]; // keysize, valsize, num-entries
  char *prefix = getenv("MEMO_DIR");
  if (!prefix) prefix = "./";
  char *filename = new char [strlen(prefix) + strlen(fn) + 6];
  strcpy(filename, prefix);
  strcat(filename, fn);
  strcat(filename, ".data");
  FILE *fp = fopen(filename, "rb");
  printf("Restore_Table (%s)\n", fn);
  Memo_Fn *mf = Memo_Fn::Functions->Find(fn);
  if ((!fp) && mf) {
    printf("Unable to open <%s> for reading or function not initialized.\n", filename);
  } else {
    if (fread((void *) header, sizeof(unsigned int), 3, fp)) {
      int keysize = header[0], valsize = header[1], numelt = header[2];
      mf->Clrhash(2 * numelt);
      //printf("keysz is %d, valsz is %d, num is %d\n", header[0], header[1], header[2]);
      char *val = new char [valsize];
      for(unsigned int i=0; i<numelt; i++) {
        char *key = new char [keysize];
        if (!fread((void *) key, sizeof(char), (size_t) keysize, fp) ||
            !fread((void *) val, sizeof(char), (size_t) valsize, fp) ) {
          printf("Only able to read in %d values. %d values not read in.\n", i, header[2] - i);
          break;
        } else {
          mf->Puthash(key, val);
        }
      }
      delete [] val;
    } else {
      printf("Unable to read header in file <%s>.\n", filename);
    }
  }
  fclose(fp);
  delete [] filename;
  //printf("Left Restore_Table, _N is %d, _M is %d.\n", mf->_N, mf->_M);
  return;
};

void Memo_Fn::Store_Table (const char *fn) {
  unsigned int header[3]; // keysize, valsize, num-entries
  char *prefix = getenv("MEMO_DIR");
  if (!prefix) prefix = "./";
  char *filename = new char [strlen(prefix) + strlen(fn) + 5];
  strcpy(filename, prefix);
  strcat(filename, fn);
  strcat(filename, ".data");
  FILE *fp = fopen(filename, "wb");
  Memo_Fn *mf = Memo_Fn::Functions->Find(fn);
  if ((!fp) && mf) {
    printf("Unable to open <%s> for writing or function not initialized.\n", filename);
  } else {
    header[0] = mf->_argsize;
    header[1] = mf->_valsize;
    header[2] = mf-> _N;
    fwrite((void *) header, sizeof(unsigned int), (size_t) 3, fp);
    for(unsigned int i=0; i< mf->_M; i++) {
      Memo_Node *np = (mf->_table)[i];
      while (np) {
        fwrite((void *) np->key, sizeof(char), mf->_argsize, fp);
        fwrite((void *) np->value, sizeof(char), mf->_valsize, fp);
        np = np->next;
      }
    }
  }
  fclose(fp);
  delete [] filename;
  return;
};

#include <stdarg.h>

// ---------------------------------------------------------------------------
// Uses a variable length argument list so the memoization tool and handle
// any arguments.

void Copy_Args (char *buf, int nargs, ...) {
  va_list ap;
  va_start(ap, nargs);
  size_t offset = 0;
  for(int i=0; i<nargs; i++) {
    size_t size = va_arg(ap, size_t);
    memcpy(buf+offset, va_arg(ap, char *), size);
    offset += size;
  }
  va_end(ap);
}

