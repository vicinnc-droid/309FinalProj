// tests/final/test_final.cpp — YOUR TEST SUITE (spec §8).
//
// You need at least 20 tests. The 8 examples below are given and count:
//   Memory  (4): heap, lru, bst, ctx
//   Policy  (2): pol x2
//   Skills  (2): graph, index
// Write at least 12 more of your own, covering the list in spec §8.
// Name tests <area>_<what> with the areas heap, lru, bst, ctx, pol, graph,
// index, so the summary groups them.
//
//   ./build/test_final              run everything
//   ./build/test_final lru_         only tests whose names start with lru_
//   ./build/test_final =lru_evicts_least_recently_used    one test, exactly
//   ./build/test_final --list       list test names
//
// If a sanitizer error (ASan/UBSan) aborts the run, the tests after it do
// not run: rerun the failing test alone with =its_name and read the FIRST
// stack frame that is in your own file.
//
// CHECK_EQ(a, b) prints both values when it fails (vectors too), so prefer
// it over CHECK(a == b).
//
// Helpers you can use (tests/test_helpers.h): TempDir, write_text,
// write_skill, FixedPolicy, ScriptedConfirmer, LinesInput, StringOutput,
// parse_ok, args1. ManualClock is in policy/policy.h.

#include "../mini_test.h"
#include "../test_helpers.h"
#include <chrono>
#include "memory/context_builder.h"
#include "memory/memory_index.h"
#include "memory/memory_store.h"
#include "policy/policies.h"
#include "policy/policy_chain.h"
#include "skills/dep_graph.h"
#include <stdexcept>
#include "skills/skill_catalog.h"
#include "skills/skill_index.h"
#include "util/lru_cache.h"
#include "util/min_heap.h"
#include <iostream>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <random>
#include <vector>
#include <algorithm>

// =========================================================================
// Memory — 4 examples
// =========================================================================

// Example 1 (heap): items come back smallest first, duplicates included.
TEST(heap_pops_in_order) {
    MinHeap<int> h;
    for (int x : {5, 1, 4, 1, 3}) h.push(x);
    CHECK_EQ(h.size(), std::size_t{5});
    CHECK_EQ(h.top(), 1);
    std::vector<int> got;
    while (!h.empty()) got.push_back(h.pop());
    CHECK_EQ(got, (std::vector<int>{1, 1, 3, 4, 5}));
}

// Example 2 (lru): the least recently USED entry is evicted, and get()
// counts as a use.
TEST(lru_evicts_least_recently_used) {
    LruCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);   // "a" is now the most recent
    c.put("c", 3);                    // full: "b" must go
    CHECK(c.contains("a"));
    CHECK(!c.contains("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// Example 3 (bst): removing a node with two children keeps the tree sorted,
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_two_children) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(70));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.find(80)->text, std::string("m80"));
    CHECK_EQ(t.size(), std::size_t{4});
}

// Example 4 (ctx): the worked example in spec §4.4.
TEST(ctx_spec_example) {
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 3rd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, false},       // 5  dropped 2nd
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    ContextPlan p = select_context(items, 50, 2);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{50});
    CHECK(!p.over_budget);
}

// =========================================================================
// Policy — 2 examples
// =========================================================================

// Example 5 (pol): the sliding window. A request exactly `window` seconds
// after an allowed one no longer counts it.
TEST(pol_rate_limit_window_boundary) {
    ManualClock clock(100);
    RateLimitPolicy p(2, 10.0, clock);   // at most 2 per 10 s
    CommandRequest req;
    req.program = "ls";
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // t = 102: two in the window
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 110: 100 has left (110 - 100 = 10)
    CHECK(p.tracked() <= 2u);
}

// Example 6 (pol): first Deny wins and later policies are not asked; with no
// Deny, the FIRST Ask is returned unchanged.
TEST(pol_chain_first_deny_stops_first_ask_wins) {
    auto ask1 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask1");
    auto ask2 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask2");
    PolicyChain chain;
    REQUIRE(chain.add(std::make_unique<FixedPolicy>(Decision::Kind::Allow, "ok")));
    REQUIRE(chain.add(std::move(ask1)));
    REQUIRE(chain.add(std::move(ask2)));
    CommandRequest req;
    req.program = "git";
    Decision d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Ask);
    CHECK_EQ(d.policy, std::string("ask1"));

    auto deny = std::make_unique<FixedPolicy>(Decision::Kind::Deny, "no");
    auto after = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "after");
    FixedPolicy* after_ptr = after.get();   // still valid: the chain owns it now
    REQUIRE(chain.add(std::move(deny)));
    REQUIRE(chain.add(std::move(after)));
    d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Deny);
    CHECK_EQ(d.policy, std::string("no"));
    CHECK_EQ(after_ptr->calls, 0);     // never evaluated: the chain stopped at the Deny
}

// =========================================================================
// Skills — 2 examples
// =========================================================================

// Example 7 (graph): post-order load order, and a cycle message that lists
// only the nodes still on the DFS path (b is already finished).
TEST(graph_order_and_cycle_message) {
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) g.add_node(n);
    g.add_edge("a", "b");   // a requires b
    g.add_edge("a", "c");
    g.add_edge("b", "d");
    g.add_edge("c", "d");   // diamond: d is reached twice, but it is not a cycle
    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    g.add_edge("c", "a");   // now a -> c -> a is a cycle
    CHECK(!g.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> c -> a"));
}

// Example 8 (index): rank by number of distinct query words; ties go to the
// smaller doc id.
TEST(index_ranking_and_ties) {
    SkillIndex theOffInd;
    theOffInd.add(0, "format numbers");
    theOffInd.add(1, "csv report with table and numbers");
    theOffInd.add(2, "table format");
    theOffInd.add(3, "unrelated");
    CHECK_EQ(theOffInd.search("csv table numbers", 10), (std::vector<std::size_t>{1, 0, 2}));
    CHECK_EQ(theOffInd.search("format table", 1), (std::vector<std::size_t>{2}));
    REQUIRE(theOffInd.postings("numbers") != nullptr);
    CHECK_EQ(*theOffInd.postings("numbers"), (std::vector<std::size_t>{0, 1}));
}

// =========================================================================
// Your tests (at least 12 more). Spec §8 lists what they must cover.
// =========================================================================

//test number 9 - testing heap when it is emoty
TEST(heap_when_it_isempty) {
    MinHeap<int> theHeap;
   bool p = false;

    bool onT = false;
    

    try {

        theHeap.top();

    }
    catch (const std::out_of_range&) {


        onT = true;
    }

    try {
        theHeap.pop();
    }
    catch (const std::out_of_range&) {
        p = true;
    }

    CHECK(onT);
    CHECK(p);

    CHECK(theHeap.empty());



}
//test number 10
//edge cases
TEST(heap_edge_cases) {
    
    std::vector<int> items{20, 1, 4, 16, 43};
    CHECK(top_k(items, 0).empty());
    CHECK_EQ(top_k(items, 10),(std::vector<int>{43, 20, 16, 4, 1}));


    CHECK_EQ(top_k(items, 2), (std::vector<int>{43, 20}));

    std::vector<int> empty;

    CHECK(top_k(empty, 3).empty());



}

//test 11
TEST(heap_large) {
    std::vector<int> ele;

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(0, 1000000);

    //100,000 random numebrs
    for (int num = 0; num < 100000; num++) {

        ele.push_back(dist(rng));


    }

    auto clean = ele;

    //look at perfromance
    auto begine = std::chrono::steady_clock::now();
    auto result = top_k(ele, 10);
    auto end = std::chrono::steady_clock::now();
    auto heap_time =std::chrono::duration<double, std::milli>(end-begine).count();
    begine = std::chrono::steady_clock::now();



    std::sort(clean.begin(), clean.end(), std::greater<int>());
    end = std::chrono::steady_clock::now();



    auto sort_time =std::chrono::duration<double, std::milli>(end - begine).count();

    clean.resize(10);

    //checks that the methods produces the same results
    CHECK_EQ(result, clean);

    std::cout << "tk time: " << heap_time << " ms\n";
    std::cout << "the sort time was  " << sort_time << " ms\n";
}

//test number 12
// test the capcity
TEST(lru_cap_limit) {
    LruCache<std::string, int> capy(0);
    capy.put("f", 1);

    CHECK_EQ(capy.size(), std::size_t{0});
    CHECK(capy.get("f")==nullptr);
    CHECK_EQ(capy.stats().misses, std::size_t{1});
    CHECK_EQ(capy.stats().evictions,std::size_t{0});

    LruCache<std::string, int> capyO(1);

    capyO.put("f", 1);
    capyO.put("z", 2);

    CHECK(!capyO.contains("f"));
    CHECK(capyO.contains("z"));


    CHECK_EQ(capyO.size(), std::size_t{1});



    CHECK_EQ(capyO.stats().evictions, std::size_t{1});

}

//test number 13
TEST(lru_stats) {
    LruCache<std::string, int> capy(2);

    capy.put("f", 1);
    capy.put("y", 2);
    capy.put("f", 11);

    CHECK_EQ(capy.keys_mru_to_lru(),
        (std::vector<std::string>{"f", "y"}));

   CHECK_EQ(capy.stats().evictions, std::size_t{0});
   CHECK_EQ(capy.stats().hits, std::size_t{0});

    REQUIRE(capy.get("f") != nullptr);
    CHECK_EQ(*capy.get("f"), 11);

    CHECK(capy.get("missing") == nullptr);

   CHECK_EQ(capy.stats().hits, std::size_t{2});
    CHECK_EQ(capy.stats().misses, std::size_t{1});

    capy.put("z", 3);

    CHECK_EQ(capy.stats().evictions, std::size_t{1});
    capy.clear();
    CHECK_EQ(capy.size(), std::size_t{0});
    CHECK_EQ(capy.stats().hits, std::size_t{2});

    CHECK_EQ(capy.stats().misses, std::size_t{1});


    CHECK_EQ(capy.stats().evictions, std::size_t{1});





}
//test number 14
TEST(lru_eraser) {
    LruCache<std::string, int> capy(5);

    capy.put("v", 1);
    capy.put("i", 2);
    capy.put("c", 3);
    capy.put("t", 4);
    capy.put("o", 5);

    //remove o
    CHECK(capy.erase("o"));
    CHECK_EQ(capy.keys_mru_to_lru(),
        (std::vector<std::string>{"t", "c", "i", "v"}));

    //remove c
    CHECK(capy.erase("c"));
    CHECK_EQ(capy.keys_mru_to_lru(),
        (std::vector<std::string>{"t", "i", "v"}));

    //remove v
    CHECK(capy.erase("v"));
    CHECK_EQ(capy.keys_mru_to_lru(),
        (std::vector<std::string>{"t", "i"}));

    CHECK(!capy.erase("missing"));

    CHECK_EQ(capy.stats().evictions, std::size_t{0});
}
//tset number 15
TEST(bst_when_removing) {
    MemoryIndex memI;

    for (std::uint64_t id : {5, 9, 7, 2, 6}) {
        REQUIRE(memI.insert(MemoryRecord{id, "test"}));
    }

    
    CHECK(memI.remove(2));//test removing leafs

    CHECK(memI.find(2)==nullptr);

    
    CHECK(memI.remove(7));//node with a child
    CHECK(memI.find(7) == nullptr);//make sure is null
    CHECK(memI.find(6) != nullptr);//make sure prev is not null
    CHECK(memI.remove(5));//root removal

    std::vector<std::uint64_t> ids;

    memI.for_each_in_order([&](const MemoryRecord& r) {


        ids.push_back(r.id);

    });

    CHECK_EQ(ids, (std::vector<std::uint64_t>{6, 9}));
    CHECK_EQ(memI.size(), std::size_t{2});

    CHECK(!memI.remove(100));
}
//test number 16
TEST(bst_dupes) {
    MemoryIndex memI;
    CHECK_EQ(memI.height(), std::size_t{0});


    for (std::uint64_t id : {5, 9, 7, 2, 6}) {


        REQUIRE(memI.insert(MemoryRecord{id, "test"}));

    }

    //when there are two oft he same IDS
    CHECK(!memI.insert(MemoryRecord{9,"duplicate"}));

    CHECK_EQ(memI.size(),std::size_t{5});



    CHECK_EQ(memI.height(), std::size_t{4});
    memI.clear();

   CHECK_EQ(memI.height(),std::size_t{0});
    
    CHECK_EQ(memI.size(), std::size_t{0});



}
//test number 17
TEST(bst_height) {
    MemoryIndex orderly;
    MemoryIndex rando;

    std::vector<std::uint64_t> ids;

    //1000 ids
    for (std::uint64_t el = 1; el <= 1000; el++) {


        orderly.insert(MemoryRecord{el, "test"});

        ids.push_back(el);



    }
    std::mt19937 rng(42);

    std::shuffle(ids.begin(), ids.end(), rng);

    for (std::uint64_t id : ids) {


        rando.insert(MemoryRecord{id,"test"});

    }

    CHECK_EQ(orderly.size(), std::size_t{1000});
    CHECK(rando.height() < orderly.height());
    CHECK_EQ(rando.size(), std::size_t{1000});


    CHECK_EQ(orderly.height(), std::size_t{1000});
    

    std::cout << "the height is- "<<orderly.height() << "\n";

    std::cout << "shuffeld height - "<< rando.height() <<"\n";
}
//test number 18
TEST(ctx_mesprot) {
    std::vector<ContextItem> items{ {Role::System, 10, false}, {Role::Tool, 10, true},{Role::Tool, 10, false}, {Role::Assistant, 10, false}, {Role::User, 10, false}};

    ContextPlan theeP = select_context(items, 30, 1);
    CHECK_EQ(theeP.keep, (std::vector<std::size_t>{0, 1, 4}));
    CHECK_EQ(theeP.total_tokens, std::size_t{30});
    

    CHECK(!theeP.over_budget);


}
//test numebr 19
TEST(ctx_budget) {
    std::vector<ContextItem> items{
        {Role::System, 20, false},
        {Role::Tool, 10, false},
        {Role::Assistant, 15, true},
        {Role::User, 10, false}};

    ContextPlan p = select_context(items, 20, 1);

    //try to remove message tha has bee nprotected
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 2, 3}));
    CHECK_EQ(p.total_tokens, std::size_t{45});


    CHECK(p.over_budget);


}

//test number 20
//allowed list testing
TEST(pol_test1) {



    AllowlistPolicy p({"puppy", "turtle", "horsey"});
    CommandRequest theCom;

    theCom.program = "puppy";
    CHECK(p.evaluate(theCom).kind==Decision::Kind::Allow);

    theCom.program = "horsey";
    CHECK(p.evaluate(theCom).kind==Decision::Kind::Allow);

//denied programs from list that were not allowed
theCom.program = "whale";
CHECK(p.evaluate(theCom).kind ==Decision::Kind::Deny);


    theCom.program = "PUPPY";

    CHECK(p.evaluate(theCom).kind == Decision::Kind::Deny);


}
// test number 21
TEST(pol_test2) {
    ArgumentPatternPolicy p({"chicken", "burger", ""});

    CommandRequest theCom;
    theCom.program = "pork";

    theCom.args = {"-l"};



    CHECK(p.evaluate(theCom).kind== Decision::Kind::Allow);  

    //not allowed
    theCom.program = "john";


    theCom.args = {"chicken", "/"};

    CHECK(p.evaluate(theCom).kind == Decision::Kind::Deny);

    theCom.program = "yo";
    theCom.args = {"hello burger"};

   CHECK(p.evaluate(theCom).kind ==Decision::Kind::Deny);
}
//test number 22
TEST(pol_test3) {
    ConfirmPolicy p({"beans", "rice"});

    CommandRequest theCom;

     theCom.program = "beans";
   CHECK(p.evaluate(theCom).kind == Decision::Kind::Ask);

    theCom.program = "rice";

    CHECK(p.evaluate(theCom).kind == Decision::Kind::Ask);

    //not permitted
    theCom.program = "tortilla";
    CHECK(p.evaluate(theCom).kind == Decision::Kind::Allow);


}
//test number 23
//chains that are nested
TEST(pol_test4) {
    PolicyChain theOutside;

    CommandRequest theComm;
    theComm.program = "ls";

    //case for an empty chain
    CHECK(theOutside.evaluate(theComm).kind == Decision::Kind::Deny);
    auto theinny = std::make_unique<PolicyChain>();




    REQUIRE(theinny->add(std::make_unique<FixedPolicy>(Decision::Kind::Deny, "inner_deny") ) );
    REQUIRE(theOutside.add(std::make_unique<FixedPolicy>( Decision::Kind::Allow,"outer_allow")));
    //check outside us being added
    REQUIRE(theOutside.add(std::move(theinny)));


    Decision theDecy = theOutside.evaluate(theComm);
    //save deny policy
    CHECK(theDecy.kind==Decision::Kind::Deny);


    CHECK_EQ(theDecy.policy,std::string("inner_deny"));
}
//test number 24
//graoh chain testing
TEST(graph_test1) {

    DepGraph theGragra;

    for (const char* n : {"j", "k", "o", "z"}) {



        theGragra.add_node(n);

    }

    theGragra.add_edge("j", "k");

    theGragra.add_edge("k", "o");

    std::vector<std::string> order;



    std::string error; //there should be an error

  REQUIRE(theGragra.order_from("j", &order, &error));

    CHECK_EQ(order, (std::vector<std::string>{"o","k", "j"}));

    theGragra.add_edge("z","o");

    //alphabetical order
    CHECK_EQ(theGragra.dependents("o"),(std::vector<std::string>{"k", "z","j"}));
}
//test number 25
//looping
TEST(graph_test2) {
DepGraph theGragra;

theGragra.add_node("g"); //add g

theGragra.add_edge("g", "g");//add an edge



std::vector<std::string> order;
std::string error; //shiuld throw error

CHECK(!theGragra.order_from("g", &order, &error));


CHECK_EQ(error, std::string("cycle: g -> g"));




}
//test number 26
TEST(graph_test3) {
    DepGraph theGragra;
//add all the edges and nodes
    theGragra.add_node("a");
    theGragra.add_node("k");
    theGragra.add_node("z");
    theGragra.add_edge("a", "k");
    theGragra.add_edge("k", "z");
    theGragra.add_edge("z", "a");

    std::vector<std::string> order;


    std::string error;//should throw an error

    CHECK(!theGragra.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> k -> z -> a"));
}
//test number27
TEST(graph_test4) {



    DepGraph theGragra;

    theGragra.add_node("s");
    theGragra.add_edge("s", "z");



    std::vector<std::string> order;


    std::string error;
    // z isnt found
    CHECK(!theGragra.order_from("s",&order,&error));
    CHECK_EQ(error, std::string("missing: z (required by s)"));// s requires z



}
//test number 28
//duplicate words
TEST(index_test1) {


    SkillIndex theOffInd;

    theOffInd.add(0,"dog dog dog cat");
    theOffInd.add(1, "dog bird");
theOffInd.add(2, "cat bird");


    REQUIRE(theOffInd.postings("dog") != nullptr);

    CHECK_EQ(*theOffInd.postings("dog"),
        (std::vector<std::size_t>{0, 1}));

    //score should not go up when duplicate words found
    CHECK_EQ(theOffInd.search("dog dog cat", 3),(std::vector<std::size_t>{0, 1, 2}));



    //check all of teh words
    CHECK_EQ(theOffInd.word_count(), std::size_t{3});

    CHECK(theOffInd.postings("fish") == nullptr );
CHECK(theOffInd.search("fish", 10).empty());


    CHECK(theOffInd.search("dog", 0).empty());

    CHECK(theOffInd.search("",10).empty());





}
//test number 29
//the performaces of the indexs
TEST(index_test2) {
    for (std::size_t n : {100, 1000, 5000}) {
        SkillIndex ix;
        std::vector<std::string> docs;

        //create the docs
        for (std::size_t id = 0; id < n; id++) {



            std::string text = "animals!!!";


            if (id%5== 0) {


                text = text + " dog";


            }

            if (id%7 == 0) {

                text = text + " cat";


            }

            docs.push_back(text);

            ix.add(id, text);
            
        }

        std::string query = "dog cat";
        int repeats = 100;
    std::vector<std::size_t> onCour;
        std::vector<std::size_t> dexied;
        

        //try the index search
        auto start = std::chrono::steady_clock::now();

        for (int numy = 0; numy <repeats; numy++) {


            dexied = ix.search(query, 10);

        }

        auto end = std::chrono::steady_clock::now();

        double index_time= std::chrono::duration<double, std::milli>(end -start).count()/repeats;

        //test the search 
        start = std::chrono::steady_clock::now();

        for (int i = 0; i < repeats; i++) {
            
            
            onCour = linear_search(docs, query, 10);

        }

        end = std::chrono::steady_clock::now();

        //create liner time to test functionality
        double linear_time =  std::chrono::duration<double, std::milli>(end-start).count()/repeats;

        
        CHECK_EQ(dexied, onCour);//searches will have the same result

        std::cout << "\nDocuments: " << n << "\n";

        std::cout << "Index average: " << index_time << " ms\n";

        std::cout << "Linear average: " << linear_time << " ms\n";



    }


}


int main(int argc, char** argv) { return mt::run_all(argc, argv); }
