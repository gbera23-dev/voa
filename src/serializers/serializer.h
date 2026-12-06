// GENERIC SERIALIZER INTERFACE


#ifndef __SERIALIZER__ 
#define __SERIALIZER__

#include <stddef.h>
#include <stdint.h> 


/*
Tries to serialize a given message, returns 0 if serialization 
was unsuccessfull, -1 otherwise. 

Puts serialized message into the passed argument.      
*/
int32_t serialize(void* obj, char* msg, size_t* num_bytes); 

/*
Tries to deserialize a given message, returns 0 if deserialization
was unsuccessfull, -1 otherwise.

Puts deserialized message into the passed argument 
*/
int32_t deserialize(char* msg, void* obj); 

#endif 