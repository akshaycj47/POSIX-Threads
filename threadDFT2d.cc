// Threaded two-dimensional Discrete FFT transform
// AKSHAY SAWANT
// ECE8893 Project 2

#include <iostream>
#include <string>
#include <math.h>
#include "Complex.h"
#include "InputImage.h"

using namespace std;

void Transform2D(const char* inputFN);
void ThreadSpawn();
void* Transform2DTHread(void* v);
void Transform1D(Complex* h, int N, Complex* W, bool flag);
void MyBarrier_Init();
void MyBarrier(int myId);
void BitRev(Complex* input, Complex* output);
unsigned ReverseBits(unsigned v);
void Twiddle();
void Transpose(Complex* input, Complex* output);
bool flag;

// Global variable visible to all threads
Complex* ImageData;
int ImageWidth;
int ImageHeight;
int N = 1024;
Complex* Helper = new Complex[N*N];
Complex* W = new Complex[N/2];
int nThreads = 16;

// This is for MyBarrier
int P = nThreads + 1;
int count;
pthread_mutex_t countMutex;
bool* localCheck;
bool globalCheck;


int main(int argc, char** argv)
{
  string fn("Tower.txt"); // Default file name
  if (argc > 1) fn = string(argv[1]);  // if name specified on cmd line
  // Program begins here.
  Transform2D(fn.c_str()); // Perform the transform.
}  
  
void Transform2D(const char* inputFN) 
{ 
  /*********************** Performing 2D Transform ****************************/

  InputImage image(inputFN);  // Create the helper object for reading the image
  ImageData = image.GetImageData();
  ImageWidth = image.GetWidth();
  ImageHeight = image.GetHeight();
  
  cout<<"Generating Image File MyInputImage.txt"<<endl;
  image.SaveImageData("MyInputImage.txt", ImageData, ImageWidth, ImageHeight);
 
  // Performing Bit Reversal
  BitRev(ImageData, Helper);

  // Calculating the Twiddle matrix for N/2 weights
  flag = 1;
  Twiddle();  

  // Spawn the threads and perform the 1D Transform
  ThreadSpawn();
  // Main thread now waits until all child threads completed.
  MyBarrier(16);   // Main thread will have myId = 16
  // At this point all threads have completed their task

  cout<<"Generating Image File MyAfter1D.txt"<<endl;
  image.SaveImageData("MyAfter1D.txt", ImageData, ImageWidth, ImageHeight);
  
  // Calculating the transpose of the matrix
  Transpose(ImageData, Helper);
  
  // Performing Bit Reversal
  BitRev(ImageData, Helper);

  // Spawn the threads and perform the 2D Transform
  ThreadSpawn();
  // Main thread now waits until all child threads completed.
  MyBarrier(16);   // Main thread will have myId = 16
  // At this point all threads have completed their task
  
  // Calculating the transpose of the matrix
  Transpose(ImageData, Helper);
  cout<<"Generating Image File MyAfter2D.txt"<<endl;
  image.SaveImageData("MyAfter2D.txt", ImageData, ImageWidth, ImageHeight);  

  /*********************** Performing Inverse Transform ***************************/

  // Calculating the Twiddle matrix for N/2 weights
  flag = 0;
  Twiddle();

  // Performing Bit Reversal
  BitRev(ImageData, Helper);

  // Spawn the threads and perform the 1D Transform
  ThreadSpawn();
  // Main thread now waits until all child threads completed.
  MyBarrier(16);   // Main thread will have myId = 16
  // At this point all threads have completed their task
  
  // Calculating the transpose of the matrix
  Transpose(ImageData, Helper);

  // Performing Bit Reversal
  BitRev(ImageData, Helper);

  // Spawn the threads and perform the 2D Transform
  ThreadSpawn();
  // Main thread now waits until all child threads completed.
  MyBarrier(16);   // Main thread will have myId = 16
  // At this point all threads have completed their task

  // Calculating the transpose of the matrix
  Transpose(ImageData, Helper);

  // Discarding values less than 0.9
  for(int i = 0; i < N*N; i++)
  {
    if(ImageData[i].real < 0.9  && ImageData[i].imag < 0.9)
    {
      ImageData[i].real = 0;
      ImageData[i].imag = 0;
    }
  }

  cout<<"Generating Image File MyAfterInverse.txt"<<endl;
  image.SaveImageData("MyAfterInverse.txt", ImageData, ImageWidth, ImageHeight);
  
  // Freeing up the memory that was dynamically allocated
  delete [] Helper;
  delete [] W;

}

void ThreadSpawn()
{ 
  // Initializing MyBarrier  
  MyBarrier_Init();
 
  // Starting the threads
  for (int i = 0; i < nThreads; ++i)
  {
    // Create the thread
    pthread_t pt; 
    pthread_create(&pt, 0, Transform2DTHread, (void*)i);
  }
}

// This is the starting point for each of our threads
void* Transform2DTHread(void* v)
{
  // Assigning thread number
  unsigned long myId = (unsigned long)v; 

  // Performing 1D Transform
  int startRow = myId * N/nThreads;
  for(int n = 0; n < N/nThreads; n++)
  {
    int startElement = N*(startRow + n);  
    Transform1D(ImageData + startElement, N, W, flag);
  }

  // This thread has done its job; decrement the active count and see if all have finished
  MyBarrier(myId);
   
  return 0;

}


void Transform1D(Complex* h, int N, Complex *W, bool flag)
{
  // Implement the efficient Danielson-Lanczos DFT here.
  // "h" is an input/output parameter
  // "N" is the size of the array (assume even power of 2)
  Complex temp;
  for(int np = 2; np <= N; np = np*2)
  {
    for(int i = 0; i < N; i = i + np)
    {
      for(int j = 0; j < np/2; j++)
      {
        int offset = np/2;
        temp = h[i + j];
        h[i + j] = h[i + j] + W[j*N/np] * h[i + j + offset];
        h[i + j + offset] = temp - W[j*N/np] * h[i + j + offset];
      }
    }
  }

  if(flag == 0)
  {
    for(int i = 0; i < N; i++)
    {
      h[i].real = h[i].real/N;
      h[i].imag = h[i].imag/N;
    }
  }

}

// Call MyBarrier_Init once in main
void MyBarrier_Init()
{
  count = P;
  // Initialize the mutex
  pthread_mutex_init(&countMutex,0);
  // Create and initialize the localCheck array, 1 entry per thread
  localCheck = new bool[P];
  for(int i = 0; i < P; i++)
  {
    localCheck[i] = true;
  }
  // Initialize globalCheck
  globalCheck = true;    

}

// Each thread calls MyBarrier after completing the row-wise DFT
void MyBarrier(int myId) 
{
  localCheck[myId] = !localCheck[myId];
  pthread_mutex_lock(&countMutex);
  int myCount = count;
  count--;
  pthread_mutex_unlock(&countMutex);
  if(myCount == 1)
  {
    count = P;
    globalCheck = localCheck[myId];
  }
  else
  {
    while(globalCheck != localCheck[myId]) { } // Spin
  }
    
}
 
void BitRev(Complex* input, Complex* output)
{
  // Performing the bit reversal.
  for(int n = 0; n < N; n++)
  {
    int startElement = n*N; 
    // Storing the values in a temporary matrix to perform bit reversal
    Complex* temp = new Complex[N];    
    for(int i = 0; i < N; i++)
    {
      temp[i] = input[i + startElement];
    }
    for(int i = startElement; i < startElement + N; i++)
    {
      output[i] = temp[ReverseBits(i)];
    }
    delete [] temp;
  }
  
  for(int i = 0; i < N*N; i++)
  {
    input[i] = output[i];
  }
} 
 
// Function to reverse bits in an unsigned integer
// This assumes there is a global variable N that is the
// number of points in the 1D transform.
unsigned ReverseBits(unsigned v)
{ //  Provided to students
  unsigned n = N; // Size of array (which is even 2 power k value)
  unsigned r = 0; // Return value
   
  for (--n; n > 0; n >>= 1)
    {
      r <<= 1;        // Shift return value
      r |= (v & 0x1); // Merge in next bit
      v >>= 1;        // Shift reversal value
    }
  return r;
}

void Twiddle()
{
  if(flag == 1)
  {
    for(int n = 0; n < N/2; n++)
    {
      W[n] = Complex(cos(2*M_PI*n/N), -sin(2*M_PI*n/N));
    }
  }

  if(flag == 0)
  {
    for(int n = 0; n < N/2; n++)
    {
      W[n] = Complex(cos(2*M_PI*n/N), sin(2*M_PI*n/N));
    }
  }

}

void Transpose(Complex* input, Complex* output)
{
  //Calculating the transpose.
  int pos = 0;
  for(int i = 0; i < N; i++)
  {
    for(int j = 0; j < N; j++)
    {
      output[pos] = input[i + j*N];
      pos++;
    }
  } 

  for(int i = 0; i < N*N; i++)
  {
    input[i] = output[i];
  }    
}  

