#ifndef __E15_VECTOR_H
#define __E15_VECTOR_H

#include "E15_queue.h"

template <class T> class E15_Vector
{
public:
	class E15_VectorQueueItem : public E15_QueueItem
	{
	public:
		E15_VectorQueueItem()
		{
			m_data = 0;
		}
		virtual ~E15_VectorQueueItem()
		{
			m_data = 0;
		}
	public:
		T * m_data;
	};
	public:
		
		E15_Vector()
		{
			m_list = new E15_Queue(0,0);
			m_lastPeekIndex = -1;
			m_lastPeekItem = 0;
		}
		virtual ~E15_Vector()
		{
			delete m_list;
		}
		T * operator [](int index) const
		{
			E15_Queue * pqueue = (E15_Queue * )m_list;
			int * pLast = (int *)&m_lastPeekIndex;
			E15_VectorQueueItem ** pLastItem = (E15_VectorQueueItem **)&m_lastPeekItem;
			if( !m_lastPeekItem )
			{
				(* pLastItem) = (E15_VectorQueueItem *)pqueue->At(index,0);
				*pLast = index;
				if( !m_lastPeekItem )
					return 0;
				return m_lastPeekItem->m_data;
			}

			if( index == m_lastPeekIndex)
				return m_lastPeekItem->m_data;
			if( index > m_lastPeekIndex )
			{
				while(index > m_lastPeekIndex )
				{
					(* pLastItem) = (E15_VectorQueueItem *)m_lastPeekItem->Next();
					if( !m_lastPeekItem)
						return 0;
					(*pLast)++;
				}
				return m_lastPeekItem->m_data;
			}
			if( index < 0)
				index = 0;
			
			if( ( m_lastPeekIndex - index) < index)
			{
				while(index < m_lastPeekIndex)
				{
					(* pLastItem) = (E15_VectorQueueItem *)m_lastPeekItem->Pre();
					(*pLast)--;
					if( !m_lastPeekItem)
						return 0;
				}
				return m_lastPeekItem->m_data;
			}

			(* pLastItem) = (E15_VectorQueueItem *)pqueue->At(index,0);
			*pLast = index;
			if( !m_lastPeekItem )
				return 0;
			return m_lastPeekItem->m_data;
			
		}
		unsigned int size() const
		{
			E15_Queue * pqueue = (E15_Queue * )m_list;
			return pqueue->Count();
		}
		void push_back(T * newData)
		{
			E15_VectorQueueItem * pitem = new E15_VectorQueueItem;
			pitem->m_data = newData;
			m_list->PutTail(pitem);
		}
		void erase(int index)
		{
			E15_VectorQueueItem * pitem = 0;
			if( index == m_lastPeekIndex )
			{
				if( m_lastPeekItem)
				{
					pitem = m_lastPeekItem;
					m_lastPeekItem = (E15_VectorQueueItem *)m_lastPeekItem->Next();
				}
				else
					pitem = (E15_VectorQueueItem *)m_list->RemoveAt(index,0);
			}
			else
				pitem = (E15_VectorQueueItem *)m_list->RemoveAt(index,0);
			delete pitem;
		}
		void clear()
		{
			m_lastPeekItem = 0;
			m_list->RemoveAll();
		}
		void sort(E15_Queue_Compare pf,void * param)
		{
			m_list->QSort(pf,param);
			m_lastPeekItem = 0;
		}
	private:
		E15_Queue	*m_list;
		int			m_lastPeekIndex;
		E15_VectorQueueItem * m_lastPeekItem;
};

#endif
