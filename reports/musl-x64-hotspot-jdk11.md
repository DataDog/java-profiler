---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 09:11:57 EST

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
| CPU Cores (start) | 75 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 9 |
| Allocations | 78 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 10 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 75-87 cores)</summary>

```
1796998039 75
1796998044 75
1796998049 84
1796998054 84
1796998059 84
1796998064 84
1796998069 84
1796998074 84
1796998079 84
1796998084 84
1796998089 84
1796998094 84
1796998099 84
1796998104 84
1796998109 84
1796998114 84
1796998119 84
1796998124 84
1796998129 84
1796998134 84
```
</details>

---

