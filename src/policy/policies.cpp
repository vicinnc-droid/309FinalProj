// src/policy/policies.cpp — YOU IMPLEMENT. Spec §5.2.

#include "policy/policies.h"

#include <utility>

AllowlistPolicy::AllowlistPolicy(const std::vector<std::string>& programs) {


    //put programs in the hash
    for (const auto& theP : programs) {

        programs_.insert(theP);

    }

}

Decision AllowlistPolicy::evaluate(const CommandRequest& req)  {


    //see if the prograam is permitted
    if (programs_.find(req.program)!=programs_.end()) {
        //return message
        return Decision::allow("permitted program", name());

    }


    //return message
    return Decision::deny("program not permitted", name());

}

ArgumentPatternPolicy::ArgumentPatternPolicy(std::vector<std::string> patterns) : patterns_(std::move(patterns)) {}

Decision ArgumentPatternPolicy::evaluate(const CommandRequest& req) {


    std::string theString = req.command_line();


    //see if command has a not permitted pattern
    for (const auto& pats : patterns_) {


        if (!pats.empty() &&theString.find(pats)!= std::string::npos) {



           return Decision::deny("this pattern is not allowed", name());


        }

    }

    return Decision::allow("ggood to go", name());


}

ConfirmPolicy::ConfirmPolicy(const std::vector<std::string>& programs) {


    //program reqiurement
    for (const auto& theP : programs) {

        programs_.insert(theP);


    }
}

Decision ConfirmPolicy::evaluate(const CommandRequest& req) {



    //see if confirmation is needed
    if (programs_.find(req.program)!=programs_.end()) {


        return Decision::ask("confirmation required", name());


    }

    return Decision::allow("good to go", name());
}

RateLimitPolicy::RateLimitPolicy(std::size_t max_commands, double window_seconds, const Clock& clock) : max_(max_commands), window_(window_seconds), clock_(clock) {}

Decision RateLimitPolicy::evaluate(const CommandRequest& req) {



    (void)req;

    double rn = clock_.now_seconds();
    //get rid of timestaps
    while (!times_.empty()&& rn-times_.front()>= window_) {
        times_.pop();



    }




    //see if limit is maxxed out
    if (times_.size() >= max_) {

        return Decision::deny("max", name());


    }

    //save timestap for later :)
    times_.push(rn);

    return Decision::allow("good to go", name());
}

std::size_t RateLimitPolicy::tracked() const noexcept { return times_.size(); }
