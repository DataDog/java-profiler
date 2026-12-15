---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 07:56:14 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 11 |
| Allocations | 33 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 6 |
| Sample Rate | 0.10/sec |
| Health Score | 6% |
| Threads | 5 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (4 unique values: 38-54 cores)</summary>

```
1797339158 54
1797339163 54
1797339168 54
1797339173 54
1797339178 54
1797339183 47
1797339188 47
1797339193 47
1797339198 38
1797339203 38
1797339208 38
1797339213 38
1797339218 38
1797339223 38
1797339228 38
1797339233 38
1797339238 38
1797339243 38
1797339248 38
1797339253 38
```
</details>

---

