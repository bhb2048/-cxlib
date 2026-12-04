// ---------------------------------------------------------------------------
// C++ Automated Memoization Utility (version 0.9)
//
// A utilty to permit automated memoization of functions in C++.  This file
// creates an executable that acts as a preprocessor for a C++ file.  The
// transformation converts some functions into a equivalent, memoized function.
// This preprocessor expands ordinary code into memoized code by a simple filter
// that looks for a unique comment, "// MEMOIZE" and rewrites the following
// function.  (An alternative parsing the code via tools like lex and yacc).
//
// Notes: (1) only pure functions (those whose input is purely a function of the
//            input arguments and who have no side effects) may be safely memoized.
//        (2) memoization is a space-for-time trade-off.  Some applications that
//            don't have repeated function calls, may suffer a large space penalty.
//
// For technical details on the tool, see:
//    Paul McNamee and Marty Hall, "Developing a Tool for Memoizing Functions
//                                  in C++", ACM SIGPLAN Notices, August 1998
//
// For an appreciation of how memoization can be used to solve many combinatorial
// optimization problems, see:
//    Cormen, Leiserson, and Rivest, "Introduction to Algorithms", MIT Press,
//                                   1990, chapter 16.
//
// The latest version of the tool may be downloaded from:
//   http://apl.jhu.edu/~paulmac/c++-memoization.html
//
// Feedback is encouraged, especially information about bugs and problems or
// sucesses running the code on various operating systems  (especially running
// in a Windows environment.  The tool is known to work on Sun, SGI, and HP systems.
//
// The author may be contacted at:
//     Paul McNamee
//
//     The Johns Hopkins University Applied Physics Laboratory
//     11100 Johns Hopkins Road
//     Laurel Maryland, 20723-6099  USA
//
//     paulmac@apl.jhu.edu
//     http://apl.jhu.edu/~paulmac/
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// The filter reads through the file argv[1] and looks for the word "MEMOIZE"
// at the beginning of a line followed by a newline character.  The following
// function definition is transformed into one that caches previous computations.
// Code that contains all the other source code as well as the additional code
// is written to argv[1].memoized.C.
// 
// We want to take a simple function like Foo and expand the code into a
// memoized version.  We need to:
//   1. Keep the original version of Foo around, called Foo_Original
//   2. Create a memoization wrapper function, named Foo
//   3. Group the functions inputs into a block of memory, that can be used as
//      a key in a hash table to retrived associated function output values.
//
// Note, that in order to be memoized, a function must meet the following criteria
//   0. Is repeatedly called with the same arguments (say at least 10% of calls
//      have been previously computed)
//   1. Consumes significant computational resources (say 10x the cost of
//      sqrt in math.h)
//   2. Is a pure function, that is, the output is solely a function of the
//      inputs and does not depend on global variables (or static local ones),
//      or other non-deterministic factors, such as random numbers, user input,
//      or values stored an arbitrary place in memory, found in either the
//      function to be memoized, or any function called by the memoized function.
//   3. None of the inputs are pointers or references.
//   4. The output is not a pointer or reference.
//      (Restrictions 3&4 are not absolute, but applications violating them
//      should know what they are doing)
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Here is an orginal version of a sample function Fib.
//     unsigned long Fib (int n) {
//       if (n <= 2) return 1;
//       else return (Fib(n-1) + Fib(n-2));
//     }
//
// An expanded version of Fib would look like this:
//
//     #include "Memo-Fn.h"
//     unsigned long Fib_Original (int n);
//
//     unsigned long Fib (int n) {
//       static size_t argsizes[] = {sizeof( n), };
//       static Memo_Fn mf("Fib", 1, argsizes, sizeof(unsigned long));
//       static char *args = new char [mf._argsize];
//       if (!mf.On_p())
//        return Fib_Original( n);
//       Copy_Args(args, 1, sizeof( n), (char *) (&  n));
//       Memo_Node *np = mf.Gethash(args);
//       if (np) {
//         return (* ((unsigned long *) np->value));
//       } else {
//         char *newargs = new char [mf._argsize];
//         memcpy(newargs, args, mf._argsize);
//         unsigned long New_Output = Fib_Original( n);
//         return (* (unsigned long *) ((mf.Puthash(newargs, (char *) (& New_Output)))->value));
//       }
//     }
//   
//     unsigned long Fib_Original (int n) {
//        if (n <= 2) return 1;
//        else return (Fib(n-1) + Fib(n-2));
//     }
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Known limitations:
//   1. Can't use ellipsis in input argument lists.
//   2. Can't use pointers, references
//   3. Must name arguments (no un-named arguments in a function).
//   4. The function Foo must not use the following identifiers in the formal
//      parameter list: "Foo_args", "Memoized_Output", "Foo_Original", or
//      "arglength".
//   5. If braces '{' or '}' appear inside strings or comments, they must appear
//      such that there are as many '{'s as '}'s in the function definition and
//      the ith '}' can not occur before the ith '{'.
//   6. Arrays must be in contiguous memory.
//   7. Can't be used on member functions.  Probably can't handle template args
//   8. Right now, the tool doesn't manage the growth of the cache by deleting
//      less frequently (or older) cache values.
//   
// Does handle pathological/funny cases such as:
//   1. Default args (except for struct/prototype)
//   2. trailing commas (or not)
//   3. functions returning templated values (like Array<float>)
//      where Array has a well-defined copy ctor
//   4. arrays and multi-dimensional arrays of fixed size
// ---------------------------------------------------------------------------

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE_LENGTH 128
#define FUNCTION_LENGTH 65536

void Check_File (FILE *fp, char *fname);
void Expand_Function (char *buf, FILE *fp);


// ---------------------------------------------------------------------------
// Return true if two strings are equal.

int streql(char *a, char *b) {
   return (!strcmp(a, b));
}


// ---------------------------------------------------------------------------
// Copies str into str2, replacing all occurnaces of oldch with newch.
// Warning: str2 must not be shorter than str.

void strrepl(const char *str, char oldch, char *str2, char newch) {
  int i;
  strcpy(str2, str);
   for(i=0; i<strlen(str); i++) {
      if (str2[i] == oldch)
         str2[i] = newch;
   }
}


// ---------------------------------------------------------------------------
// Return number of occurances of ch in str.

unsigned int strcnt (char *str, char ch) {
   unsigned int count = 0;
   char *p = str;
   while (*p) {
      if (*p == ch) count++;
      p++;
   }
   return count;
}

// ---------------------------------------------------------------------------
// Return number of occurances of ch in str.
// Note the evil!  nchars returns a static array pointer.  I can't have two calls to
// nchars in the same line!
// Paul McNamee  10/10/97

char * nchars (char c, int n) {
  static char arr[1000];
  for(int i=0; i<n; i++)
    arr[i] = c;
  arr[n] = '\0';
  return arr;
}

// ---------------------------------------------------------------------------
// 1. Open files for reading and writing.
// 2. Loop over lines in file looking for MEMOIZE token. :
// 3. If no MEMOIZE token copy line to output and continue loop.
// 4. If found MEMOIZE token, read function definition into character buffer.
// 5. Output Expanded function to fpo and continue looping over remaining lines

int main (int argc, char *argv[]) {
   FILE *fpi, *fpo;
   if (argc < 2) {
     fprintf(stderr, "Sorry, usage is \"memoize foo.C\"\n");
     exit(1);
   }
   char *filename = argv[1];
   char *suffix = ".memoized.C";
   char *outputfile;
   char buffer[FUNCTION_LENGTH] = "", token[MAX_LINE_LENGTH];
   int i;
   unsigned int count = 1;
   
   outputfile = (char *) malloc (sizeof(char) * (strlen(filename) + strlen(suffix) + 1));
   fpi = fopen(filename, "r");
   strcpy(outputfile, filename);
   strcat(outputfile, suffix);
   fpo = fopen(outputfile, "w");
   Check_File(fpi, filename);
   Check_File(fpo, outputfile);
   
   // Okay, now down to business!
   while (fgets(token, MAX_LINE_LENGTH, fpi)) {
      if (streql(token, "// MEMOIZE\n") || streql(token, "/* MEMOIZE */")) {
         int ch;
         while (isspace(ch=fgetc(fpi)))
            ; // Yes, empty
         i=0;
         while(ch != '{') {
            buffer[i++] = ch;
            ch = fgetc(fpi);
         }
         buffer[i++] = '{';
         count = 1;
         while(count) {
            ch = fgetc(fpi);
            if (ch == '{') count++;
            if (ch == '}') count--;
            buffer[i++] = ch;
         }
         Expand_Function(buffer, fpo);
      } else {
         fputs(token, fpo);
      }
   }
   return 0;  /* Important for makefile, 0 means no error code */
}





// ---------------------------------------------------------------------------
// Checks to see if a file pointer is valid.  If not, the program exits.

void Check_File (FILE *fp, char *fname) {
   if (!fp) {
      fprintf(stderr, "Unable to open file %s, exiting.\n", fname);
      exit(0);
   }
}




// ---------------------------------------------------------------------------
// Assumes strlen(str) >= 1.  Removes a trailing comma if present.

void Remove_Trailing_Comma(char *str) {
   char *loc;
   if (*(loc = (str + strlen(str)) -1) == ',')
      *loc = '\0';
}


// ---------------------------------------------------------------------------
// Read the charater buffer containing the function to be memoized.  Return
// a null-terminated char string (type) containing the return type of the
// function The format of a function definition will be:
// "type1 type2 typen id ( arglist )".
// To get the type Go to the '(' and back up to a non-space (last char of id).
// Then back up to a space (there must be one, since all functions must have
// a return type). The return type is from the beginning of buf to the char ptr.

void Get_Return_Type (char *type, char *buf) {
   char *p=buf, *q=buf, *r=type;
   // Go forward to the first '('
   while (*++p != '(')
      ;
   // Back up to the first non-whitespace
   p--;
   while (isspace(*p))
      p--;
   // Now back up to the first space
   while (!(isspace(*p) || (*p == '*')))  // Change 10/10/97  JPM  (funcs returning ptr)
     //   while (!isspace(*p))
      p--;

   // Okay, the string from q to p should be the return type.
   //   while (q != p)  // What about one-character identifiers?
   while (q <= p)  // What about one-character identifiers?
      *(r++) = *(q++);
   *r = '\0';
}


// ---------------------------------------------------------------------------
// Read the charater buffer containing the function to be memoized.  Return
// a null-terminated char string, name, containing the name of the function
// The format of a function definition will be: "type1 type2 typen name ( arglist )".
// To get the function identifier: Go to the '(' and back up to a non-space
// (last char of id).  Then back up to a space (there must be one).  Read from
// the space to the last char.

void Get_Function_Name(char *name, char *buf) {
   char *p=buf, *q, *r=name;
   // Go forward to the first '('
   while (*++p != '(')
      ;
   // Back up to the first non-whitespace
   p--;
   while (isspace(*p))
      p--;
   q = p+1;
   // Now back up to the first space and go one forward
   while (!(isspace(*p) || (*p == '*')))  // Change 10/10/97  JPM  (funcs returning ptr)
      p--;
   p++;
   // Okay, the string from p to q should be the return name.
   while (p != q)  // What about one-character identifiers?
      *(r++) = *(p++);
   *r = '\0';
}


// ---------------------------------------------------------------------------
// Read the charater buffer containing the function to be memoized.  Return
// a null-terminated char string (type) containing the argument list of the
// function.  If the list doesn't contain a trailing comma, add one for
// parsing convenience.  To get the arglist, read from the first left
// parenthesis to a matching right parenthesis. (Note, could be confused by
// string/char literals as default arguments that contain parens).

void Get_Arglist (char *arglist, char *buf) {
   char *p=buf, *q=arglist, ch;
   int count;
   // Go forward to the first '('
   while (*++p != '(')
      ;
   count = 1;
   if (*(p+1) == ')') {
      printf("Memoizing function that takes no arguments! <%s>, exiting...\n", buf);
      exit(0);
   }
   while(count) {
      ch = *(++p);
      if (ch == '(') count++;
      if (ch == ')') count--;
      *(q++) = ch;
   }
   q-=2;  // Should be safe
   if (*q != ',') *(++q) = ',';
   *(++q) = '\0';
}


// ---------------------------------------------------------------------------
// Read the charater buffer containing the function to be memoized.  Return
// a null-terminated char string (type) containing the body of the function.
// To find the body, discard cards until the first left brace.  Copy until
// matching right brace is found.

void Get_Body (char *body, char *buf) {
   char *p=buf, *q=body, ch;
   int count;
   
   // Go forward to the first '{'
   while (*++p != '{')
      ;
   *q++ = '{';
   count = 1;
   while(count) {
      ch = *(++p);
      if (ch == '{') count++;
      if (ch == '}') count--;
      *(q++) = ch;
   }
   *(++q) = '\0';
}


// ---------------------------------------------------------------------------
// Read the charater buffer containing the comma seperated argument list of the
// function.  Remove all but the variable names, seperated by commas.
// E.g. Tranform "unsigned long int x, double y = 5.0 , float z," into "x, y, z,".
// Assume no default args with commas in them (i.e. function calls)

void Get_Call_Variable_List (char *var_list, char *arglist) {
   // Algorithm: 1. Tokenize by commas
   //            2. If string contains '=', pick id before
   //            3. Otherwise, pick id before comma
   char *args = (char *) malloc(sizeof(char) * (strlen(arglist) + 2));
   char *tok, *loc, *end, *start;
   strcpy(args, ",");
   strcat(args, arglist);
   tok = strtok(args, ",");
   loc = tok + strlen(tok);
   while (tok) {
      // Is there an "="?
      if (!(loc = strchr(tok, '='))) {
         loc = tok + strlen(tok);
      }
      loc--;  // On char before '=/,'
      while(isspace(*loc))
         loc--;
      end = loc + 1;
      while(!isspace(*loc))
         loc--;
      start = loc++;

      strncat(var_list, start, (end - start));
      strcat(var_list, ",");
      tok = strtok(NULL, ",");
   }
   free(args);
}

// ---------------------------------------------------------------------------
// Like strcpy but function removes [foo] from variables.
            
void Copy_String_Without_Arrays (char *newstr, char *oldstr) {
  char *p = oldstr, *q = newstr;
  while (*p != '\0' && *p != '[') {
    *(q++) = *(p++);
  }
  while (*p != '\0' && *p != ']') 
     p++;
  if (*p != '\0')
     Copy_String_Without_Arrays(q, ++p);
}

// ---------------------------------------------------------------------------
// New function 10/10/97.  Function determines the size (number of elements)
// in an argument if that argument is an array.  Paul McNamee
            
void Get_Sizes_of_Array_Arguments (int *arrsizes, char *oldstr) {
  int arg=0;
  char *p = oldstr;
  while (*p != '\0' && *p != '[') {
    if ((*p) == ',') {
      arg++;
    }
    p++;
  }
  // Okay, now I might be looing at an array
  if ((*p) == '[') {
    p++;
    if (atoi(p) == 0) {
      fprintf(stderr, "\n\t**********************************************\n"
                      "\tWarning: the tool only supports arrays of fixed sizes.\n"
                      "\t#defines can't be used for array sizes.  Sorry.\n"
                      "\tOffending code: \"%s\"\n"
                      "\t**********************************************\n\n"
              , oldstr);
    }
    arrsizes[arg] *= (int) atoi(p);
    
    //    fprintf(stderr, "String(%s)  Arg(%d) Size(%d)\n", oldstr, arg, arrsizes[arg]);
  }
  while (*p != '\0' && *p != ']') 
     p++;
  if (*p != '\0')
     Get_Sizes_of_Array_Arguments(&(arrsizes[arg]), ++p);
}

// ---------------------------------------------------------------------------
// New function 10/10/97.  Function determines the number of dimensions in
// in an argument if that argument is an array.  Paul McNamee
            
void Get_Array_Dimensions (int *arrdims, char *oldstr) {
  int arg=0;
  char *p = oldstr;
  while (*p != '\0' && *p != '[') {
    if ((*p) == ',') {
      arg++;
    }
    p++;
  }
  // Okay, now I might be looing at an array
  if ((*p) == '[') {
    p++;
    (arrdims[arg]) ++;
    //fprintf(stderr, "String(%s)  Arg(%d) Size(%d)\n", oldstr, arg, arrdims[arg]);
  }
  while (*p != '\0' && *p != ']') 
     p++;
  if (*p != '\0')
     Get_Array_Dimensions(&(arrdims[arg]), ++p);
}

// ---------------------------------------------------------------------------
// This is the workhorse function involved in memoization a particular function.
// This function expands the function stored in buf, into equivalent code that
// checks to see if the inputs have been seen previously. The modified code
// is output to the output stream, fp.
//
// (Need to remove default args from struct and prototype)
//
// Added the (fairly ugly) code to get for arrays and generate correct sizeofs
// and copies.  10/10/97 Paul McNamee

void Expand_Function (char *buf, FILE *fp) {
   char ret_type[MAX_LINE_LENGTH] = "";
   char name[MAX_LINE_LENGTH] = "";
   char arglist[FUNCTION_LENGTH] = "";
   char body[FUNCTION_LENGTH] = "";
   char call_list[FUNCTION_LENGTH] = "";
   char argsize_list[FUNCTION_LENGTH] = "";
   char call_invocation_list[FUNCTION_LENGTH] = "";
   int arg_is_array[MAX_LINE_LENGTH];
   int array_dimensions[MAX_LINE_LENGTH];
   for(int i=0; i<MAX_LINE_LENGTH; i++) {
     arg_is_array[i] = 1;
     array_dimensions[i] = 0;
   }

   char *pc;
   
   Get_Return_Type(ret_type, buf);
   Get_Function_Name(name, buf);
   Get_Arglist(arglist, buf);
   Get_Body(body, buf);

   // 3 copies of list because strtok is destructive!  You notice this when
   // you look at the same string later.
   Get_Call_Variable_List(call_list, arglist);
   Copy_String_Without_Arrays(argsize_list, call_list);
   Get_Sizes_of_Array_Arguments(arg_is_array, call_list);
   Get_Array_Dimensions(array_dimensions, call_list);

//   Copy_String_Without_Arrays(argsize_list, call_list);
//   Copy_String_Without_Arrays(call_invocation_list, call_list);
   strcpy(call_list, argsize_list);
   strcpy(call_invocation_list, call_list);
   Remove_Trailing_Comma(arglist);
   Remove_Trailing_Comma(call_invocation_list);

   // Need to include Memo-Fn for prototypes!
   fprintf(fp, "#include \"Memo-Fn.h\"\n");

   // Print out the prototype for the original (now internal) function
   fprintf(fp, "%s %s_Original (%s);\n\n", ret_type, name, arglist);

   // Print out the new memoized version of the function:
   fprintf(fp, "%s %s (%s) {\n", ret_type, name, arglist);
   
   // Figure out the sizes of the key (arguments) and return value
   pc = strtok(argsize_list, ",");
   fprintf(fp, "  static size_t argsizes[] = {");
   int nargs = 0;
   while (pc) {
     //fprintf(stderr, "Array Size of (%s) is %d %d\n", pc, arg_is_array[nargs], array_dimensions[nargs]);
     if (arg_is_array[nargs] == 1)
       fprintf(fp, "sizeof(%s), ", pc);
     else
       fprintf(fp, "sizeof(%s %s) * %d, ", nchars('*', array_dimensions[nargs]), pc, arg_is_array[nargs]);
     nargs++;
     pc = strtok(NULL, ",");
   }
   fprintf(fp, "};\n");
   //   fprintf(fp, "  static int valuesize = sizeof(%s);\n\n", ret_type);

   fprintf(fp, "  static Memo_Fn mf(\"%s\", %d, argsizes, sizeof(%s));\n", name, nargs, ret_type);

   // args was a static char *, should I make it static to reduce mallocing?
   fprintf(fp, "  static char *args = new char [mf._argsize];\n");

   // 8/98 (Added checking for disabled memoization)
   fprintf(fp, "  if (!mf.On_p())\n");
   fprintf(fp, "    return %s_Original(%s);\n", name, call_invocation_list);
   
   // Assignment of arguments into string for hashing!
   fprintf(fp, "  Copy_Args(args, %d", nargs);
   pc = strtok(call_list, ",");
   nargs = 0;
   while (pc) {
     if (array_dimensions[nargs] == 0) {
       fprintf(fp, ", sizeof(%s), (char *) (& %s)", pc, pc);
     } else {
       // Note the evil!  nchars returns a static array pointer.  I can't have two calls to
       // nchars in the same line!
       fprintf(fp, ", sizeof(%s %s) * %d,", nchars('*', array_dimensions[nargs]), pc, arg_is_array[nargs]);
       fprintf(fp, " (char *) (%s %s)", nchars('*', array_dimensions[nargs]-1), pc);
     }
     nargs++;
     pc = strtok(NULL, ",");
   }
   fprintf(fp, ");\n");

   // Check for previous call
   fprintf(fp, "  Memo_Node *np = mf.Gethash(args);\n");
   fprintf(fp, "  if (np) {\n");
   fprintf(fp, "    return (* ((%s *) np->value));\n", ret_type);
   fprintf(fp, "  } else {\n");
   // Now copying key is done in Puthash! 5/29/96 JPM
   fprintf(fp, "    char *newargs = new char [mf._argsize];\n");
   fprintf(fp, "    memcpy(newargs, args, mf._argsize);\n");
   // No previous call found, Compute via original function definition.
   fprintf(fp, "    %s New_Output = %s_Original(%s);\n", ret_type, name, call_invocation_list);
   
//        // At this point in a potential call tree, Foo_Original may have called Foo
//        // recursively. If this did occur, then args (static == one copy) has been
//        // written over.  Therefore we should recopy the input arguments into args in
//        // order to puthash correctly to the proper table entry.  (This is because of
//        // not having closures!)

   fprintf(fp, "    return (* (%s *) ((mf.Puthash(newargs, (char *) (& New_Output)))->value));\n", ret_type);
   fprintf(fp, "  }\n");
   fprintf(fp, "}\n\n");

   // Print out the orginalbody of the , but change id to id_Original
   fprintf(fp, "%s %s_Original (%s) %s\n", ret_type, name, arglist, body);
   
}


