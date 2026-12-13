// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once
#include <turjan/layout.h>
#include <stdexcept>
namespace typelior_test {
inline void layout_require(bool value,const char* message) {if(!value) throw std::runtime_error(message);}
// Compare retained source, shaping and physical geometry against independent cold flow.
inline void require_same_layout(const turjan::LayoutResult& a,const turjan::LayoutResult& b) {
    layout_require(a.pages.size()==b.pages.size() && a.issues.size()==b.issues.size(),"Cached pagination/issues changed");
    for(std::size_t p=0;p<a.pages.size();++p) {
        const auto& x=a.pages[p];const auto& y=b.pages[p];layout_require(x.lines.size()==y.lines.size() && x.cells==y.cells && x.frames==y.frames && x.borders==y.borders && x.rows.size()==y.rows.size() && x.display_number==y.display_number,"Cached page structure changed");
        for(std::size_t n=0;n<x.rows.size();++n) {
            const auto& u=x.rows[n];const auto& v=y.rows[n];
            layout_require(u.table==v.table && u.row==v.row && u.left==v.left && u.top==v.top && u.width==v.width && u.height==v.height && u.vertical_clip==v.vertical_clip && u.repeated==v.repeated && u.continues_before==v.continues_before && u.continues_after==v.continues_after && u.source_height==v.source_height,"Cached row geometry changed");
        }
        for(std::size_t n=0;n<x.lines.size();++n) {
            const auto& u=x.lines[n];const auto& v=y.lines[n];
            layout_require(u.story==v.story && u.text_column==v.text_column && u.repeated==v.repeated && u.page_break_after==v.page_break_after,"Cached line ownership changed");
            layout_require(u.paragraph==v.paragraph && u.first==v.first && u.last==v.last && u.left==v.left && u.top==v.top && u.width==v.width && u.height==v.height && u.baseline==v.baseline && u.rotation==v.rotation && u.vertical_clip==v.vertical_clip && u.horizontal_clip==v.horizontal_clip && u.background==v.background && u.background_band==v.background_band && u.runs.size()==v.runs.size() && u.carets.size()==v.carets.size() && u.clusters.size()==v.clusters.size() && u.images==v.images && u.rules==v.rules,"Cached line appearance changed");
            for(std::size_t r=0;r<u.runs.size();++r) {
                const auto& c=u.runs[r];const auto& d=v.runs[r];layout_require(c.style==d.style && c.x==d.x && c.shaped.text==d.shaped.text && c.shaped.size==d.shaped.size && c.shaped.glyphs.size()==d.shaped.glyphs.size(),"Cached shaping input changed");
                layout_require(c.first==d.first && c.generated==d.generated && c.baseline_shift==d.baseline_shift && c.inline_scale==d.inline_scale && c.shaped.graphemes==d.shaped.graphemes && c.shaped.missing_clusters==d.shaped.missing_clusters && c.shaped.ascender==d.shaped.ascender && c.shaped.descender==d.shaped.descender && c.shaped.line_gap==d.shaped.line_gap,"Cached run/source metrics changed");
                for(std::size_t g=0;g<c.shaped.glyphs.size();++g) {
                    const auto& i=c.shaped.glyphs[g];const auto& j=d.shaped.glyphs[g];
                    layout_require(i.id==j.id && i.cluster==j.cluster && i.advance_x==j.advance_x && i.advance_y==j.advance_y && i.offset_x==j.offset_x && i.offset_y==j.offset_y && i.ligature_carets==j.ligature_carets,"Cached glyph positions changed");
                }
            }
            for(std::size_t c=0;c<u.carets.size();++c) layout_require(u.carets[c].byte_offset==v.carets[c].byte_offset && u.carets[c].x==v.carets[c].x && u.carets[c].approximate==v.carets[c].approximate,"Cached carets changed");
            for(std::size_t c=0;c<u.clusters.size();++c) layout_require(u.clusters[c].first==v.clusters[c].first && u.clusters[c].last==v.clusters[c].last && u.clusters[c].left==v.clusters[c].left && u.clusters[c].right==v.clusters[c].right,"Cached clusters changed");
        }
    }
}
}
