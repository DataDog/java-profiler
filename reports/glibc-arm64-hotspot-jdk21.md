---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 06:29:18 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 82 |
| Sample Rate | 1.37/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 54-59 cores)</summary>

```
1796901922 54
1796901927 54
1796901932 54
1796901937 54
1796901942 54
1796901947 54
1796901952 54
1796901957 54
1796901962 54
1796901967 54
1796901972 54
1796901977 54
1796901982 54
1796901987 54
1796901992 54
1796901997 54
1796902002 54
1796902007 54
1796902012 54
1796902017 59
```
</details>

---

