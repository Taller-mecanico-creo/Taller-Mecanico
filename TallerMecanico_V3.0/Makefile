CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -I.

SRCS = utilidades/Validaciones.cpp \
       utilidades/Formatos.cpp \
       taller/Taller.cpp \
       taller/OperacionesTaller.cpp \
       vehiculos/Vehiculo.cpp \
       vehiculos/OperacionesVehiculos.cpp \
       ordenes/DetalleOrden.cpp \
       ordenes/OrdenServicio.cpp \
       ordenes/OperacionesOrdenes.cpp

OBJS   = $(SRCS:.cpp=.o)
TARGET = taller_mecanico.exe

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) -o $@ $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean