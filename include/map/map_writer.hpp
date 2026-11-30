#ifndef MAP_MAP_WRITER_HPP
# define MAP_MAP_WRITER_HPP

# include "map/map_data.hpp"
# include "map/map_messages.hpp"

# include <ostream>
# include <vector>

// Grava o mapa no formato v1 canônico (ver docs/03-formato-de-mapas.md): comentários do topo, cabeçalho,
// grade entre "grid" e "end" e a lista de objetos (spawn, portas, saída, inimigos, itens).
// Comentários do meio do arquivo não são guardados no MapData e se perdem.
// Recusa (false + erro) mapa com letras v0 ainda não resolvidas: chame resolveMapObjects antes.
// É o mesmo gravador que o editor vai usar.
bool writeMap(const MapData& map, std::ostream& out, std::vector<MapMessage>& messages);

#endif
