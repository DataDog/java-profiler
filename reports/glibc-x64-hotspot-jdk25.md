---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 11:17:41 EST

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
| CPU Cores (start) | 85 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 12 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (2 unique values: 83-85 cores)</summary>

```
1797350999 85
1797351004 85
1797351009 85
1797351014 85
1797351019 85
1797351024 85
1797351029 85
1797351034 85
1797351039 85
1797351044 85
1797351049 85
1797351054 85
1797351059 85
1797351064 85
1797351069 85
1797351074 85
1797351079 83
1797351084 83
1797351089 83
1797351094 85
```
</details>

---

