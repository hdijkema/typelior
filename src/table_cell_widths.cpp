// SPDX-License-Identifier: LGPL-3.0-or-later
#include "table_cell_widths.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
namespace typelior {
using namespace turjan;
// One shared grid cannot satisfy unequal overlapping selected spans independently.
// Reject that ambiguity before changing any column or publishing a document edit.
std::vector<Twips> cell_column_widths(const Table& table,const std::vector<Twips>& widths,
    const std::vector<StoryId>& targets,Twips requested,bool percent) {
    auto validation=table; validation.column_widths=widths; validate_table_widths(validation);
    if(widths.empty() || targets.empty() || requested<=0) throw std::invalid_argument("Enter a valid cell width");
    std::vector<std::pair<std::size_t,std::size_t>> spans;
    for(auto target:targets) {
        const auto address=table_cell_address(table,target);
        if(!address) throw std::invalid_argument("Cell is not owned by this table");
        spans.push_back({address->column,address->column+address->columns});
    }
    std::sort(spans.begin(),spans.end()); spans.erase(std::unique(spans.begin(),spans.end()),spans.end());
    for(std::size_t n=1;n<spans.size();++n) if(spans[n].first<spans[n-1].second)
        throw std::invalid_argument("Selected cells have overlapping column spans; use Column properties");
    const auto total=std::accumulate(widths.begin(),widths.end(),std::int64_t{0});
    const auto assigned=std::int64_t(requested)*static_cast<std::int64_t>(spans.size());
    std::vector<bool> covered(widths.size(),false); auto result=widths;
    // Cumulative rounding preserves the requested total exactly, including narrow
    // columns. Canonical validation rejects a result without usable text space.
    auto scale=[&](const std::vector<std::size_t>& columns,std::int64_t target) {
        std::int64_t old=0,cumulative=0,previous=0; for(auto c:columns) old+=widths[c];
        for(auto c:columns) {
            cumulative+=widths[c]; const auto next=std::llround(static_cast<double>(target)*cumulative/old);
            if(next-previous>INT32_MAX) throw std::invalid_argument("Enter a valid cell width");
            result[c]=static_cast<Twips>(next-previous); previous=next;
        }
    };
    for(const auto& [first,last]:spans) {
        std::vector<std::size_t> columns;
        for(auto c=first;c<last;++c) { columns.push_back(c); covered[c]=true; }
        scale(columns,requested);
    }
    if(percent) {
        std::vector<std::size_t> rest; for(std::size_t c=0;c<widths.size();++c) if(!covered[c]) rest.push_back(c);
        if((!rest.empty() && assigned>=total) || (rest.empty() && std::abs(assigned-total)>static_cast<std::int64_t>(spans.size()/2)))
            throw std::invalid_argument("Cell percentages must leave room for every column");
        if(!rest.empty()) scale(rest,total-assigned);
        else if(assigned!=total) {
            std::vector<std::size_t> last;
            for(auto c=spans.back().first;c<spans.back().second;++c) last.push_back(c);
            scale(last,requested+total-assigned);
        }
    }
    validation.column_widths=result; validate_table_widths(validation); return result;
}
}
