---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 11:17:42 EST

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
| CPU Cores (start) | 59 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 73 |
| Sample Rate | 1.22/sec |
| Health Score | 76% |
| Threads | 9 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 46-64 cores)</summary>

```
1797351014 59
1797351019 59
1797351024 59
1797351029 59
1797351034 59
1797351039 59
1797351044 59
1797351049 64
1797351054 64
1797351059 64
1797351064 64
1797351069 64
1797351074 64
1797351079 46
1797351084 46
1797351089 46
1797351094 46
1797351099 46
1797351104 46
1797351109 46
```
</details>

---

