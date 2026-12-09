---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:42:56 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 10 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 44 |
| Sample Rate | 0.73/sec |
| Health Score | 46% |
| Threads | 11 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (2 unique values: 42-47 cores)</summary>

```
1796834221 42
1796834226 42
1796834231 42
1796834236 42
1796834241 42
1796834246 47
1796834251 47
1796834256 47
1796834261 47
1796834266 47
1796834271 47
1796834276 47
1796834281 47
1796834286 47
1796834291 47
1796834296 47
1796834301 47
1796834306 47
1796834311 47
1796834316 47
```
</details>

---

