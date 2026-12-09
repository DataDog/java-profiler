---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:41:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 34 |
| CPU Cores (end) | 29 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 109 |
| Sample Rate | 1.82/sec |
| Health Score | 114% |
| Threads | 9 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 38 |
| Sample Rate | 0.63/sec |
| Health Score | 39% |
| Threads | 12 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 29-34 cores)</summary>

```
1796834226 34
1796834231 34
1796834236 34
1796834241 34
1796834246 29
1796834251 29
1796834256 29
1796834261 29
1796834266 29
1796834271 29
1796834276 29
1796834281 29
1796834286 29
1796834291 29
1796834296 29
1796834301 29
1796834307 29
1796834312 29
1796834317 29
1796834322 29
```
</details>

---

