# Independent repeated-image and paragraph packages

The stdlib-only OPC fixture constructs 300 editable paragraphs, one table and six placements of one generated PNG under a binary extension/content type. A named style enables automatic spacing while each body paragraph explicitly cancels it and retains a solid fill. Independent ZIP/XML checks cover three strict saves, shared output resource identity, direct false overrides and style policy. Patterned shading, invalid flags and non-image binary data reject. No private prose/resources are embedded. The fixture mode supplies ordinary native/headless tests without downloading data.

The parser-budget cases generate comments around one minimal paragraph: slightly over one million XML nodes must be admitted, while over two million must reject. They cover the expanded but finite per-part budget independently of repeated document serialization and avoid spending layout time on generated source.
