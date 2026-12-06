// GENERIC SERIALIZER INTERFACE


#ifndef __SERIALIZER__ 
#define __SERIALIZER__

/*
Tries to serialize a given message, returns NULL if serialization 
was unsuccessfull, serialized message otherwise.   
*/
char* serialize(void* msg, size_t* num_bytes); 

/*
Tries to deserialize a given message, returns NULL if deserialization
was unsuccessfull, deserialized message otherwise
*/
void* deserialize(char* msg); 

#endif 