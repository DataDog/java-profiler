---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 23:58:11 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 8 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 9 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 42-45 cores)</summary>

```
1797569679 42
1797569684 42
1797569689 42
1797569694 42
1797569699 42
1797569704 42
1797569709 42
1797569714 42
1797569719 42
1797569724 42
1797569729 42
1797569734 42
1797569739 42
1797569744 42
1797569749 42
1797569754 42
1797569759 42
1797569764 42
1797569769 42
1797569774 42
```
</details>

---

