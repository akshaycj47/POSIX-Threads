// Threaded two-dimensional Discrete FFT transform
// AKSHAY SAWANT
// ECE8893 Project 2


#include <iostream>
#include <string>
#include <math.h>

#include "Complex.h"
#include "InputImage.h"

// You will likely need global variables indicating how
// many threads there are, and a Complex* that points to the
// 2d image being transformed.

using namespace std;

void Transform2D();
void* Transform2DTHread(void* v);
void Transform1D(Complex* h, int N);
void MyBarrier_Init();
void MyBarrier();
unsigned ReverseBits(unsigned v);

int main(int argc, char** argv)
{
   // if name specified on cmd line
  // Program begins here.
  Transform2D(); // Perform the transform.
}  
  
void Transform2D() 
{ 
  // Do the 2D transform here.
  int N = 16;
  Complex input[16] = {0,1,2,1,1,2,3,2,2,3,4,3,1,2,3,2};  
  Complex reverse[16];
  for(int i = 0; i<N; i++)
  {
    reverse[i] = input[ReverseBits(i)];
    cout<<"reverse["<<i<<"] = "<<reverse[i]<<endl;
  }
  // Create 16 threads
  int nThreads = 16;
  // Wait for all threads complete
  // Write the transformed data
}

void* Transform2DTHread(void* v)
{ // This is the thread startign point.  "v" is the thread number
  // Calculate 1d DFT for assigned rows
  // wait for all to complete
  // Calculate 1d DFT for assigned columns
  // Decrement active count and signal main if all complete
  return 0;
}

void Transform1D(Complex* h, int N)
{
  // Implement the efficient Danielson-Lanczos DFT here.
  // "h" is an input/output parameter
  // "N" is the size of the array (assume even power of 2)
}

// GRAD Students implement the following 2 functions.
// Undergrads can use the built-in barriers in pthreads.

// Call MyBarrier_Init once in main
void MyBarrier_Init()// you will likely need some parameters)
{
}

// Each thread calls MyBarrier after completing the row-wise DFT
void MyBarrier() // Again likely need parameters
{
}
  
// Function to reverse bits in an unsigned integer
// This assumes there is a global variable N that is the
// number of points in the 1D transform.
unsigned ReverseBits(unsigned v)
{ //  Provided to students
  unsigned n = 16; // Size of array (which is even 2 power k value)
  unsigned r = 0; // Return value
   
  for (--n; n > 0; n >>= 1)
    {
      r <<= 1;        // Shift return value
      r |= (v & 0x1); // Merge in next bit
      v >>= 1;        // Shift reversal value
    }
  return r;
}

                  

