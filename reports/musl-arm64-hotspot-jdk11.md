---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 09:11:57 EST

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
| CPU Cores (start) | 60 |
| CPU Cores (end) | 55 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 102 |
| Sample Rate | 1.70/sec |
| Health Score | 106% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 32 |
| Sample Rate | 0.53/sec |
| Health Score | 33% |
| Threads | 9 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (2 unique values: 55-60 cores)</summary>

```
1796998050 60
1796998055 60
1796998060 60
1796998065 60
1796998070 60
1796998075 60
1796998080 60
1796998085 60
1796998090 60
1796998095 60
1796998100 60
1796998105 60
1796998111 60
1796998116 60
1796998121 60
1796998126 60
1796998131 60
1796998136 60
1796998141 60
1796998146 60
```
</details>

---

