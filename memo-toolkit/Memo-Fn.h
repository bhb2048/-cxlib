// ---------------------------------------------------------------------------
// A utilty to permit automated memoization of functions in C++.  This class
// consists of class definitions for the Memo_Fn class (which stores information
// about a memoized function) and the internally used Key_Value_Pair class
// used in the cache's hashtable.
//
// For technical details on the tool, see:
//    Paul McNamee and Marty Hall, "Developing a Tool for Memoizing Functions
//                                  in C++", ACM SIGPLAN Notices, August 1998  
//   
//  3/96 Paul McNamee (c) 1996, 1997, 1998
// ---------------------------------------------------------------------------

#ifndef NOMEMO

#ifndef MEMO_FN_H
#define MEMO_FN_H

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#define DEFAULT_TABLE_SIZE 101

// ---------------------------------------------------------------------------
class Key_Value_Pair {
   public:
      Key_Value_Pair() : key(NULL), value(NULL), next(NULL) { ; };
      ~Key_Value_Pair() {
         delete [] key;
         delete [] value;
         delete next;
      };
      Key_Value_Pair *next;
      char *key;
      char *value;
};

typedef Key_Value_Pair Memo_Node;

// ---------------------------------------------------------------------------
class Memo_Fn {
   private:
      Memo_Fn *_left;          // a left pointer for the tree of Memo_Fn objects
      Memo_Fn *_right;         // a right pointer for the tree of Memo_Fn objects
      char *_fname;            // function name (of memoized function)
      Memo_Node **_table;      // The cache
      size_t *_argsizes;       // array of argument sizes in memoized function
      float _threshold;        // for the hashtable
      float _resize_ratio;     // for the hashtable
      unsigned int _N;         // number of entries
      unsigned int _num_calls; // Counts the number of calls (for profiling usage)
      unsigned int _M;         // capacity of the table
      unsigned short _nargs;   // number of args in the memoized function
      unsigned short _valsize; // size of the return value 
      unsigned char _on;       // flag to disable memoization of this function
   public:
      static Memo_Fn *Functions;    // Tree of Memo_Fn objects
      unsigned short _argsize;      // The size of all the input arguments
  private:
      float stddev () const;        // Used for profiling information about hashing
      float mean () const;
  public:
      Memo_Fn(char *name, unsigned short nargs, size_t *asizes, unsigned short vsize);
      ~Memo_Fn();
      unsigned int Hash(const char *);
      Memo_Node *Gethash(char *);
      Memo_Node *Puthash(char *, char *);
      void Sethash(const char *key, const char *value);
      void Rehash();
      void Clrhash (int size = DEFAULT_TABLE_SIZE);
      const char *GetName() { return _fname; };
      unsigned char On_p() { return _on; };
      
      void Insert(Memo_Fn *mf);
      Memo_Fn * Find(const char *fn);
      static void On(const char *fn);  
      static void Off(const char *fn);
      static void Clear_Table (const char *fn);
      static void Print_Summary(const char *fn);
      static void Restore_Table(const char *fn);
      static void Store_Table(const char *fn);
};

void Copy_Args (char *buf, int nargs, ...);

#endif

#endif

