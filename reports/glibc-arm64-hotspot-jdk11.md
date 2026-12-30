---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-30 09:52:52 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 48 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 7 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 10 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 38-48 cores)</summary>

```
1798642097 48
1798642102 48
1798642107 48
1798642112 48
1798642117 48
1798642122 48
1798642127 43
1798642132 43
1798642137 43
1798642142 43
1798642147 43
1798642152 43
1798642157 43
1798642162 43
1798642167 43
1798642172 43
1798642177 43
1798642182 43
1798642187 38
1798642192 38
```
</details>

---

