#ifndef GAME_ECS_HPP
# define GAME_ECS_HPP

# include <cstddef>
# include <vector>

// ECS por tipo: cada tipo de componente vive num vetor próprio (ComponentStore),
// e a entidade é só um número. Sistemas percorrem a store do componente que importa.
typedef unsigned int EntityId;
const EntityId NO_ENTITY = 0xFFFFFFFFu;

// Vetor denso de componentes + dono de cada um + índice esparso id -> posição.
// Remover troca com o último (a ordem não é garantida).
// Atenção: add() pode realocar; não guarde ponteiros/referências da mesma store entre dois add().
template <typename T>
class ComponentStore
{
	private:
		std::vector<T> data;
		std::vector<EntityId> owners;
		std::vector<int> index;	// por id; -1 = sem componente

	public:
		T& add(EntityId id, const T& value = T())
		{
			if (id >= this->index.size())
				this->index.resize(id + 1, -1);
			if (this->index[id] >= 0)
			{
				this->data[static_cast<std::size_t>(this->index[id])] = value;
				return this->data[static_cast<std::size_t>(this->index[id])];
			}
			this->index[id] = static_cast<int>(this->data.size());
			this->data.push_back(value);
			this->owners.push_back(id);
			return this->data.back();
		}

		bool has(EntityId id) const
		{
			return id < this->index.size() && this->index[id] >= 0;
		}

		T* get(EntityId id)
		{
			if (!this->has(id))
				return 0;
			return &this->data[static_cast<std::size_t>(this->index[id])];
		}

		const T* get(EntityId id) const
		{
			if (!this->has(id))
				return 0;
			return &this->data[static_cast<std::size_t>(this->index[id])];
		}

		void remove(EntityId id)
		{
			if (!this->has(id))
				return;
			std::size_t pos = static_cast<std::size_t>(this->index[id]);
			std::size_t last = this->data.size() - 1;
			if (pos != last)
			{
				this->data[pos] = this->data[last];
				this->owners[pos] = this->owners[last];
				this->index[this->owners[pos]] = static_cast<int>(pos);
			}
			this->data.pop_back();
			this->owners.pop_back();
			this->index[id] = -1;
		}

		std::size_t size() const { return this->data.size(); }
		T& at(std::size_t i) { return this->data[i]; }
		const T& at(std::size_t i) const { return this->data[i]; }
		EntityId ownerAt(std::size_t i) const { return this->owners[i]; }

		void clear()
		{
			this->data.clear();
			this->owners.clear();
			this->index.clear();
		}
};

#endif
