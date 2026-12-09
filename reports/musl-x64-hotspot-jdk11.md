---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:42:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 46 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 11 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 39-56 cores)</summary>

```
1796834205 46
1796834210 46
1796834215 48
1796834220 48
1796834225 48
1796834230 48
1796834235 39
1796834240 39
1796834245 39
1796834250 39
1796834255 39
1796834260 39
1796834266 39
1796834271 39
1796834276 39
1796834281 39
1796834286 39
1796834291 39
1796834296 39
1796834301 39
```
</details>

---

