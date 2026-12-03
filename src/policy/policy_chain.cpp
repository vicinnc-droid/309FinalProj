// src/policy/policy_chain.cpp — YOU IMPLEMENT. Spec §5.3.

#include "policy/policy_chain.h"

#include <utility>

bool PolicyChain::add(std::unique_ptr<Policy> child) {
    //null policy case
    if (child==nullptr) {


        return false;

    }
    else {
        children_.push_back(std::move(child) );
    }



    return true;

}
std::size_t PolicyChain::size() const noexcept { return children_.size(); }

//Evaluation
Decision PolicyChain::evaluate(const CommandRequest& req) {



    // no policies case
    if (children_.empty()) {

        return Decision::deny("there are no policies in here :o", name());
        
    }

    Decision returnVal = Decision::allow("the policies are allowed", name());

    for (const auto& theOne : children_) {
        
        Decision theNow = theOne->evaluate(req);


        //denied and returned
        if (theNow.kind == Decision::Kind::Deny) {



            return theNow;
        }



        // Save only the first Ask decision
        if (theNow.kind == Decision::Kind::Ask &&returnVal.kind == Decision::Kind::Allow) {

            returnVal = theNow;


        }
    }

    return returnVal;
}
