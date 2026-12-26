---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-26 00:04:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 12 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (1 unique values: 25-25 cores)</summary>

```
1798261190 25
1798261195 25
1798261200 25
1798261205 25
1798261210 25
1798261215 25
1798261221 25
1798261226 25
1798261231 25
1798261236 25
1798261241 25
1798261246 25
1798261251 25
1798261256 25
1798261261 25
1798261266 25
1798261271 25
1798261276 25
1798261281 25
1798261286 25
```
</details>

---

