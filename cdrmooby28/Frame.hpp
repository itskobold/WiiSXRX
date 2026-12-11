#ifndef FRAME_HPP
#define FRAME_HPP

#include <math.h>
#include <cstdlib>
extern "C" {
  #include <gccore.h>
}
#include "Utils.hpp"

// one frame of CD data, 2352 bytes
class Frame
{
public:
      // note that the data is uninitialized w/default constructor
   Frame()
   {
      data = new unsigned char[bytesPerFrame];
   }

   explicit Frame(const unsigned char* d)
   {
      data = new unsigned char[bytesPerFrame];
      memcpy(data, d, bytesPerFrame);
   }

   Frame(const Frame& r)
   {
      data = new unsigned char[bytesPerFrame];
      memcpy(data, r.data, bytesPerFrame);
   }

   ~Frame() { delete [] data; }

   Frame& operator=(const Frame& r)
   {
      memcpy(data, r.data, bytesPerFrame);
      return *this;
   }

   Frame& operator=(const unsigned char* buf)
   {
      memcpy(data, buf, bytesPerFrame);
      return *this;
   }

   Frame& operator=(const char* buf)
   {
      memcpy(data, buf, bytesPerFrame);
      return *this;
   }
   
   bool operator==(const Frame& r) const
   {
      return memcmp(data, r.data, bytesPerFrame) == 0;
   }

   unsigned char* operator*() const
   {
      return data;
   }

private:
   unsigned char* data;
};



#endif
