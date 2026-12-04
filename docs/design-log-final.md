# Final Project Design Log
**Author: Victor Montalvo** · **P2 code used: my own** · **P3 code used: my own**
**Tools used: The tools I used incluide Visual Studio Code, WSL Ubuntu, GitHub, and ChatGPT. I used visual studio to do my coding and pushed it to github to save my progress. I also used WSL Ubuntu to have a Linux environment on my computer. Lastly, I used Chatgpt to trouble shoot errors that came up. I could ask ChatGPT why I was getting certain error messages and it was able to tell me what I was doing wrong**

## 1. LRU cache: why get and put are O(1)
**I used a doubly linked list as well as a hash table for my chache becuase they allowed me to find points in my lists and not have to take a look at every, single one. This is an example of the time complexity being O(1). Theordering is as follows: the most recently used node is at the front while the opposite holds true for the back (least used are at back).**
**When looking at get(), you can see the pointer changes being: prev node is now pointing to the next proceeding node, and that proceeding nodes previous pointer is pointing right back at it. Both are pointing at each other. The "next" pointer is now pointing to be the head of the list. The previous head is no longer the head but instead now pointing to the current node.**
**put() on the other hand, puts the entryinto a cache that is already full and the old node is deleted so to speak. The tail now then points to the once previous node and next is now null. The hash table then no longer contains the removed entry. If there is a scenario, however, where the list is now empty, the enpoints are then updated. O(1) is much more effecient then O(n) which is why I decided on this type of list in the first place**

## 2. Heap and top_k
**top_k is O(n log k) because when inserting or removing elements it always takes O(log k) and because there are an unpreidcitable amount of elemets (n), the time complexity then becomes O(n log k). Now that we know why the time complexity is what it is, let's look at its inteded usage. top_k() is tasked with finding large elements, being 'k', and not sorting them in the process. smallest element decides if an element should take its place**
**Testing the measuremtns of both top_k and full sort, it is clear the top_k is much more effeicent as top_k had an execution time of around 10 ms while Full sort had an execution time of around 90 ms. Even though they returned the same results, top_k was the clear winner**

## 3. BST height
**My ordered vs shuffled tree heights were sequential having a tree height of 1000 while the shuffled order had a height of 22, jurastically smaller! These statistics came from me oragainzing based off of the 1,000 ID's. Sequential ID's degenerate the tree beacuase the ID's are added in sequential order so it makes the right side of the tree incredibly, incredibly long.**
**find() in a sequential tree has to visit every single node while the shuffled version produces a much more balanced and well rounded tree. An AVL tree would fix these issues as it could keep it balanced**

## 4. Three colors in DFS
**3 different states were used because we need to keep track of the nodes that have been visited, not visited, and unporocessed nodes. Gray must be different then black because if we only kept track of what was and was not visited, then cycles would not be correctly reported.**

## 5. Inverted index vs. linear scan
**Based off of the table below, it is clear to see that the methods were very similar. They both showed that indexed search was incredibly faster. This proves the more elements ther are, the index becomes more and more useful, not even making it a contest when there are so many documents**

| documents | index (ms/query) | linear (ms/query) |
|---|---|---|
| 100   |  .1 |  .8 |
| 1,000 |  .6 | 7.5 |
| 5,000 | 2.2 |  37 |

## 6. Threat model
**The default policy chain defends against programs that are not permitted as well as certain commands such as excessive ones that do not contain confirmation. It does not defend against programs that are deemed as authorized that are capable of doing many different functions such as python3 for example. Because this is a school project not as much thought needs to be put in, however, in industry, additional protections would have to be put into practice**

## 7. What I would design differently
**All in all, one thing I would deffinitly do differently would be improving my testing process. Although I met the requirement for the number of test I needed, as well as the content they had to cover, I should have been writing them more as I was coding rather then coding a full section and then testing it. This could have made it a lot faster to prevent errors as I would be able to spot the errors much easier and distinctly**
